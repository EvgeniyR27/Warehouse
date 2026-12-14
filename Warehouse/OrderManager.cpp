#include "OrderManager.h"

#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <utility>

OrderManager::OrderManager(std::shared_ptr<ILogger> logger, int maxActiveOrders)
    : logger_(std::move(logger)), maxActiveOrders_(maxActiveOrders) {
}

void OrderManager::setLogger(std::shared_ptr<ILogger> logger) {
    logger_ = std::move(logger);
}

void OrderManager::setMaxActiveOrders(int maxActiveOrders) {
    maxActiveOrders_ = maxActiveOrders;
}

int OrderManager::getMaxActiveOrders() const noexcept {
    return maxActiveOrders_;
}

void OrderManager::writeLog(LogLevel level, const std::string& source, const std::string& message) const {
    if (!logger_) {
        return;
    }
    LogEvent ev;
    ev.timestamp = LogEvent::getCurrentTimestamp();
    ev.level = level;
    ev.source = source;
    ev.message = message;
    logger_->log(ev);
}

OrderStatus OrderManager::stringToStatus(const std::string& str) {
    if (str == "Pending")   return OrderStatus::Pending;
    if (str == "Paid")      return OrderStatus::Paid;
    if (str == "Shipped")   return OrderStatus::Shipped;
    if (str == "Delivered") return OrderStatus::Delivered;
    if (str == "Cancelled") return OrderStatus::Cancelled;
    throw std::runtime_error("Unknown order status in save file: '" + str + "'");
}

int OrderManager::countActiveOrdersForCustomer(const std::string& customer) const {
    int count = 0;
    for (const auto& order : orders_) {
        if (order->getClientId() == customer &&
            order->getStatus() != OrderStatus::Delivered &&
            order->getStatus() != OrderStatus::Cancelled) {
            ++count;
        }
    }
    return count;
}

int OrderManager::countTotalActiveOrders() const {
    int count = 0;
    for (const auto& order : orders_) {
        if (order->getStatus() != OrderStatus::Delivered &&
            order->getStatus() != OrderStatus::Cancelled) {
            ++count;
        }
    }
    return count;
}

double OrderManager::calculatePaidRevenue() const {
    double revenue = 0.0;
    for (const auto& order : orders_) {
        if (order->getStatus() == OrderStatus::Paid ||
            order->getStatus() == OrderStatus::Shipped ||
            order->getStatus() == OrderStatus::Delivered) {
            revenue += Lab1Adapter::priceToRubles(order->getFinalPrice());
        }
    }
    return revenue;
}

std::shared_ptr<Order> OrderManager::createOrder(const std::string& clientId, const std::string& region) {
    if (countActiveOrdersForCustomer(clientId) >= maxActiveOrders_) {
        throw std::runtime_error("Customer '" + clientId + "' reached active order limit (" +
            std::to_string(maxActiveOrders_) + ")");
    }

    int id = nextOrderId_++;
    auto order = std::make_shared<Order>(id, clientId, region);
    order->subscribe(this);
    orders_.push_back(order);

    std::ostringstream msg;
    msg << "Order created | " << *order;
    writeLog(LogLevel::INFO, "ORDER", msg.str());

    return order;
}

std::shared_ptr<Order> OrderManager::findOrderById(int orderId) const {
    for (const auto& order : orders_) {
        if (order->getId() == orderId) {
            return order;
        }
    }
    return nullptr;
}

const std::vector<std::shared_ptr<Order>>& OrderManager::getAllOrders() const noexcept {
    return orders_;
}

void OrderManager::onOrderStatusChanged(const OrderStatusChangedEvent& event) {
    std::ostringstream msg;
    msg << "Order #" << event.orderId << " (Client: " << event.clientId << ") status changed: "
        << orderStatusToString(event.oldStatus) << " -> " << orderStatusToString(event.newStatus);

    auto order = findOrderById(event.orderId);
    if (order) {
        msg << " | " << *order;
    }
    writeLog(LogLevel::INFO, "ORDER", msg.str());
}

std::vector<OrderData> OrderManager::exportOrders(
    const std::unordered_map<int, std::string>& orderDeliveryTypes,
    const std::unordered_map<int, std::string>& orderDiscountCodes,
    const std::unordered_map<int, std::string>& orderWarehouses) const {

    std::vector<OrderData> result;
    result.reserve(orders_.size());

    for (const auto& order : orders_) {
        OrderData od;
        od.id = order->getId();
        od.customer = order->getClientId();
        od.status = orderStatusToString(order->getStatus());
        od.region = order->getRegion();
        od.deliveryCost = Lab1Adapter::priceToRubles(order->getDeliveryCost());
        od.totalAmount = Lab1Adapter::priceToRubles(order->getFinalPrice());
        od.createdAt = LogEvent::getCurrentTimestamp();

        auto delivIt = orderDeliveryTypes.find(od.id);
        od.deliveryType = (delivIt != orderDeliveryTypes.end()) ? delivIt->second : "courier";

        auto whIt = orderWarehouses.find(od.id);
        od.warehouseName = (whIt != orderWarehouses.end()) ? whIt->second : "Main";

        auto discIt = orderDiscountCodes.find(od.id);
        if (discIt != orderDiscountCodes.end() && !discIt->second.empty() && discIt->second != "none") {
            od.appliedDiscounts.push_back(discIt->second);
        }

        for (const auto& item : order->getItems()) {
            OrderItemData oid;
            oid.productId = std::stoi(item.getProductId());
            oid.productName = item.getProductName();
            oid.quantity = Lab1Adapter::quantityToInt(item.getQuantity());
            oid.priceAtOrder = Lab1Adapter::priceToRubles(item.getUnitPrice());
            oid.unitWeight = Lab1Adapter::weightToKg(item.getUnitWeight());
            od.items.push_back(std::move(oid));
        }
        result.push_back(std::move(od));
    }
    return result;
}

void OrderManager::clearOrders() {
    orders_.clear();
    nextOrderId_ = 1;
}

void OrderManager::registerRestoredOrder(std::shared_ptr<Order> order) {
    if (!order) {
        return;
    }
    int id = order->getId();
    orders_.push_back(std::move(order));
    if (id >= nextOrderId_) {
        nextOrderId_ = id + 1;
    }
}

void OrderManager::rebindObservers() {
    for (auto& order : orders_) {
        order->unsubscribe(this);
        order->subscribe(this);
    }
}