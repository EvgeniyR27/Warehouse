#include "ShopMediator.h"

#include <algorithm>
#include <cctype>
#include <map>
#include <stdexcept>
#include <utility>

namespace {
    std::string toLower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return s;
    }
} // namespace

ShopMediator::ShopMediator(std::shared_ptr<LoggingProxy> logger)
    : logger_(logger ? std::move(logger) : std::make_shared<LoggingProxy>()),
    courierProxy_(std::make_shared<DeliveryProxy>(std::make_shared<CourierDelivery>())),
    pickupProxy_(std::make_shared<DeliveryProxy>(std::make_shared<PickupDelivery>())),
    postProxy_(std::make_shared<DeliveryProxy>(std::make_shared<PostDelivery>())) {
    orderManager_.setLogger(logger_);
    warehouses_.emplace("Main", std::make_shared<WarehouseStorage>("Main", logger_));
    warehouses_.emplace("Reserve", std::make_shared<WarehouseStorage>("Reserve", logger_));
}

void ShopMediator::setLogger(std::shared_ptr<LoggingProxy> logger) {
    logger_ = std::move(logger);
    orderManager_.setLogger(logger_);
    for (auto& entry : warehouses_) {
        entry.second->setLogger(logger_);
    }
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
    if (key == "percent10" || key == "percent") {
        order.applyDiscount(std::make_shared<PercentageDiscount>(10.0));
    }
    else if (key == "cashback5" || key == "cashback") {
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
    return createOrderWithGlobalDiscounts(clientId, items, deliveryType, region, discountCode, warehouseName, {});
}

std::shared_ptr<Order> ShopMediator::createOrderWithGlobalDiscounts(
    const std::string& clientId,
    const std::vector<std::pair<int, int>>& items,
    const std::string& deliveryType,
    const std::string& region,
    const std::string& discountCode,
    const std::string& warehouseName,
    const std::vector<DiscountData>& globalDiscounts) {

    WarehouseStorage& warehouse = getWarehouse(warehouseName);
    auto deliveryProxy = resolveDeliveryProxy(deliveryType);

    warehouse.reserveItems(items);

    std::shared_ptr<Order> order;
    try {
        order = orderManager_.createOrder(clientId, region);

        for (const auto& entry : items) {
            const Product& product = warehouse.getProduct(entry.first);
            order->addItem(product, Quantity(entry.second));
        }

        order->setDelivery(deliveryProxy);
        applyDiscountPreset(*order, discountCode);

        std::string appliedSummary = toLower(discountCode);
        for (const auto& gd : globalDiscounts) {
            if (!gd.isActive) continue;
            std::string gKey = toLower(gd.type);
            if (gKey == "percent" || gKey == "percent10") {
                double pct = (gd.percent > 0.0) ? gd.percent : 10.0;
                order->applyDiscount(std::make_shared<PercentageDiscount>(pct));
            }
            else if (gKey == "cashback" || gKey == "cashback5") {
                double cb = (gd.cashbackRate > 0.0) ? gd.cashbackRate : 5.0;
                order->applyDiscount(std::make_shared<CashbackDiscount>(cb));
            }
            else if (gKey == "freedelivery") {
                order->applyDiscount(std::make_shared<FreeDeliveryDiscount>());
            }
            else if (gKey == "gift") {
                order->applyDiscount(std::make_shared<GiftDiscount>("GIFT-01", "Branded Gift", Lab1Adapter::makeWeightFromKg(0.1)));
            }
            if (appliedSummary.empty() || appliedSummary == "none") {
                appliedSummary = gKey;
            }
            else if (appliedSummary != gKey) {
                appliedSummary += "+" + gKey;
            }
        }

        orderWarehouses_[order->getId()] = warehouseName;
        orderDeliveries_[order->getId()] = deliveryProxy;
        orderDeliveryTypes_[order->getId()] = toLower(deliveryType);
        orderDiscountCodes_[order->getId()] = appliedSummary.empty() ? "none" : appliedSummary;
        return order;
    }
    catch (...) {
        if (order) {
            order->cancel();
            warehouse.releaseReservation(order->getItems());
        }
        else {
            warehouse.releaseReservation(items);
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

    order->cancel();

    auto whIt = orderWarehouses_.find(orderId);
    if (whIt != orderWarehouses_.end()) {
        WarehouseStorage& warehouse = getWarehouse(whIt->second);
        warehouse.releaseReservation(order->getItems());
    }
}

void ShopMediator::exportWarehousesState(std::vector<ProductData>& outProducts,
    std::vector<WarehouseStockData>& outStock) const {
    getWarehouse("Main").exportState(outProducts, outStock);
    getWarehouse("Reserve").exportState(outProducts, outStock);
}

std::vector<OrderData> ShopMediator::exportOrdersState() const {
    return orderManager_.exportOrders(orderDeliveryTypes_, orderDiscountCodes_, orderWarehouses_);
}

void ShopMediator::restoreFullState(const ShopMemento& memento) {
    getWarehouse("Main").clearAll();
    getWarehouse("Reserve").clearAll();
    orderManager_.clearOrders();
    orderWarehouses_.clear();
    orderDeliveries_.clear();
    orderDeliveryTypes_.clear();
    orderDiscountCodes_.clear();

    orderManager_.setMaxActiveOrders(memento.getShopSettings().maxActiveOrders);

    std::map<int, ProductData> catalog;
    for (const auto& pd : memento.getProductsData()) {
        catalog[pd.id] = pd;
    }

    for (const auto& stock : memento.getWarehouseStock()) {
        auto it = catalog.find(stock.productId);
        if (it == catalog.end()) {
            throw std::runtime_error("Corrupted snapshot: stock references missing product #" +
                std::to_string(stock.productId));
        }
        getWarehouse(stock.warehouseId).restoreProductAndStock(
            it->second, stock.quantity, stock.reservedQuantity);
    }

    for (const auto& od : memento.getOrdersData()) {
        auto restoredOrder = std::make_shared<Order>(od.id, od.customer, od.region);

        for (const auto& oid : od.items) {
            OrderItem item(
                std::to_string(oid.productId),
                oid.productName,
                Lab1Adapter::makePriceFromRubles(oid.priceAtOrder),
                Lab1Adapter::makeWeightFromKg(oid.unitWeight),
                Quantity(oid.quantity));
            restoredOrder->restoreItem(std::move(item));
        }

        auto delivProxy = resolveDeliveryProxy(od.deliveryType);
        restoredOrder->setDelivery(delivProxy);

        std::string discountSummary = "none";
        for (const auto& code : od.appliedDiscounts) {
            if (code.empty() || code == "none") continue;
            size_t plusPos = code.find('+');
            if (plusPos == std::string::npos) {
                applyDiscountPreset(*restoredOrder, code);
            }
            else {
                applyDiscountPreset(*restoredOrder, code.substr(0, plusPos));
                applyDiscountPreset(*restoredOrder, code.substr(plusPos + 1));
            }
            discountSummary = code;
        }

        OrderStatus targetStatus = OrderManager::stringToStatus(od.status);
        restoredOrder->restoreStatusSilent(targetStatus, Lab1Adapter::makePriceFromRubles(od.totalAmount));

        orderWarehouses_[od.id] = od.warehouseName.empty() ? "Main" : od.warehouseName;
        orderDeliveries_[od.id] = delivProxy;
        orderDeliveryTypes_[od.id] = toLower(od.deliveryType);
        orderDiscountCodes_[od.id] = discountSummary;

        orderManager_.registerRestoredOrder(std::move(restoredOrder));
    }
}

void ShopMediator::rebindAndNotifyObservers() {
    orderManager_.rebindObservers();
}