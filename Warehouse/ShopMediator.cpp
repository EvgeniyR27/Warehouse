#include "ShopMediator.h"
#include <algorithm>
#include <cctype>
#include <stdexcept>

namespace {
    std::string toLower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return s;
    }
}

ShopMediator::ShopMediator()
    : courierProxy_(std::make_shared<DeliveryProxy>(std::make_shared<CourierDelivery>())),
    pickupProxy_(std::make_shared<DeliveryProxy>(std::make_shared<PickupDelivery>())),
    postProxy_(std::make_shared<DeliveryProxy>(std::make_shared<PostDelivery>())) {
    warehouses_.emplace("Main", std::make_shared<WarehouseStorage>("Main"));
    warehouses_.emplace("Reserve", std::make_shared<WarehouseStorage>("Reserve"));
}

WarehouseStorage& ShopMediator::getWarehouse(const std::string& warehouseName) {
    auto it = warehouses_.find(warehouseName);
    if (it == warehouses_.end()) {
        throw std::runtime_error("Warehouse '" + warehouseName + "' does not exist (available: Main, Reserve)");
    }
    return *it->second;
}

const WarehouseStorage& ShopMediator::getWarehouse(const std::string& warehouseName) const {
    auto it = warehouses_.find(warehouseName);
    if (it == warehouses_.end()) {
        throw std::runtime_error("Warehouse '" + warehouseName + "' does not exist (available: Main, Reserve)");
    }
    return *it->second;
}

std::vector<std::string> ShopMediator::getWarehouseNames() const {
    return { "Main", "Reserve" };
}

OrderManager& ShopMediator::getOrderManager() {
    return orderManager_;
}

const OrderManager& ShopMediator::getOrderManager() const {
    return orderManager_;
}

std::shared_ptr<DeliveryProxy> ShopMediator::resolveDeliveryProxy(const std::string& deliveryType) const {
    std::string key = toLower(deliveryType);
    if (key == "courier") return courierProxy_;
    if (key == "pickup")  return pickupProxy_;
    if (key == "post")    return postProxy_;
    throw std::invalid_argument("Unknown delivery strategy '" + deliveryType +
        "'. Allowed: courier, pickup, post");
}

void ShopMediator::applyDiscountPreset(Order& order, const std::string& discountCode) {
    std::string key = toLower(discountCode);
    if (key.empty() || key == "none") {
        return;
    }
    if (key == "percent10") {
        order.applyDiscount(std::make_shared<PercentageDiscount>(10.0));
    }
    else if (key == "cashback5") {
        order.applyDiscount(std::make_shared<CashbackDiscount>(5.0));
    }
    else if (key == "freedelivery") {
        order.applyDiscount(std::make_shared<FreeDeliveryDiscount>());
    }
    else if (key == "gift") {
        order.applyDiscount(std::make_shared<GiftDiscount>("GIFT-01", "Branded Gift", Lab1Adapter::makeWeightFromKg(0.1)));
    }
    else if (key == "all") {
        order.applyDiscount(std::make_shared<PercentageDiscount>(10.0));
        order.applyDiscount(std::make_shared<CashbackDiscount>(5.0));
        order.applyDiscount(std::make_shared<FreeDeliveryDiscount>());
        order.applyDiscount(std::make_shared<GiftDiscount>("GIFT-01", "Branded Gift", Lab1Adapter::makeWeightFromKg(0.1)));
    }
    else {
        throw std::invalid_argument("Unknown discount preset '" + discountCode +
            "'. Allowed: none, percent10, cashback5, freedelivery, gift, all");
    }
}

std::shared_ptr<Order> ShopMediator::createOrder(
    const std::string& clientId,
    const std::vector<std::pair<int, int>>& items,
    const std::string& deliveryType,
    const std::string& region,
    const std::string& discountCode,
    const std::string& warehouseName) {
    WarehouseStorage& warehouse = getWarehouse(warehouseName);
    auto deliveryProxy = resolveDeliveryProxy(deliveryType);

    // 1. Атомарно проверяем и резервируем все позиции на складе
    warehouse.reserveItems(items);

    std::shared_ptr<Order> order;
    try {
        // 2. Создаём заказ в OrderManager (проверяется лимит активных заказов клиента)
        order = orderManager_.createOrder(clientId, region);

        // 3. Добавляем строки заказа из каталога склада
        for (const auto& entry : items) {
            const Product& product = warehouse.getProduct(entry.first);
            order->addItem(product, Quantity(entry.second));
        }

        // 4. Назначаем доставку через DeliveryProxy (проверка веса/региона + кэш) и акции
        order->setDelivery(deliveryProxy);
        applyDiscountPreset(*order, discountCode);

        orderWarehouses_[order->getId()] = warehouseName;
        orderDeliveries_[order->getId()] = deliveryProxy;
        return order;
    }
    catch (...) {
        // Откат при любой ошибке (недостаток лимита, недоступная доставка, неверная акция)
        if (order) {
            order->cancel();
            warehouse.releaseReservation(order->getItems());
        }
        else {
            for (const auto& entry : items) {
                std::vector<OrderItem> rollbackList;
                if (warehouse.hasProduct(entry.first)) {
                    rollbackList.emplace_back(warehouse.getProduct(entry.first), Quantity(entry.second));
                    warehouse.releaseReservation(rollbackList);
                }
            }
        }
        throw;
    }
}

void ShopMediator::confirmPayment(int orderId) {
    auto order = orderManager_.findOrderById(orderId);
    if (!order) {
        throw std::runtime_error("Order #" + std::to_string(orderId) + " not found");
    }
    if (order->getStatus() == OrderStatus::Paid) {
        // Повторная оплата не создаёт второй платёж и не меняет оборот/остатки
        return;
    }
    order->pay();
}

void ShopMediator::shipOrder(int orderId) {
    auto order = orderManager_.findOrderById(orderId);
    if (!order) {
        throw std::runtime_error("Order #" + std::to_string(orderId) + " not found");
    }
    if (order->getStatus() != OrderStatus::Paid) {
        throw std::logic_error("Order #" + std::to_string(orderId) +
            " cannot be shipped from status " + orderStatusToString(order->getStatus()));
    }

    auto delivIt = orderDeliveries_.find(orderId);
    if (delivIt == orderDeliveries_.end()) {
        throw std::runtime_error("Delivery proxy not configured for Order #" + std::to_string(orderId));
    }

    // Проверяем доступность доставки через DeliveryProxy ДО изменения статуса и списания товара
    Price deliveryCost = delivIt->second->getCost(*order);
    (void)deliveryCost;

    WarehouseStorage& warehouse = getWarehouse(orderWarehouses_.at(orderId));
    order->ship();
    warehouse.commitShipment(order->getItems());
}

void ShopMediator::deliverOrder(int orderId) {
    auto order = orderManager_.findOrderById(orderId);
    if (!order) {
        throw std::runtime_error("Order #" + std::to_string(orderId) + " not found");
    }
    order->deliver();
}

void ShopMediator::cancelOrder(int orderId) {
    auto order = orderManager_.findOrderById(orderId);
    if (!order) {
        throw std::runtime_error("Order #" + std::to_string(orderId) + " not found");
    }
    if (order->getStatus() == OrderStatus::Cancelled) {
        throw std::logic_error("Order #" + std::to_string(orderId) + " is already cancelled");
    }
    if (order->getStatus() != OrderStatus::Pending && order->getStatus() != OrderStatus::Paid) {
        throw std::logic_error("Order #" + std::to_string(orderId) +
            " cannot be cancelled in status " + orderStatusToString(order->getStatus()));
    }

    // Переводим в Cancelled (если заказ был Paid, Observer в OrderManager оформит возврат)
    order->cancel();

    // Однократно освобождаем зарезервированный остаток на складе
    auto whIt = orderWarehouses_.find(orderId);
    if (whIt != orderWarehouses_.end()) {
        WarehouseStorage& warehouse = getWarehouse(whIt->second);
        warehouse.releaseReservation(order->getItems());
    }
}