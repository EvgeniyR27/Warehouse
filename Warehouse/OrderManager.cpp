#include "OrderManager.h"
#include <sstream>
#include <stdexcept>

bool OrderManager::isOrderActive(OrderStatus status) {
    return status == OrderStatus::Pending ||
        status == OrderStatus::Paid ||
        status == OrderStatus::Shipped;
}

std::shared_ptr<Order> OrderManager::createOrder(const std::string& clientId, const std::string& region) {
    if (clientId.empty()) {
        throw std::invalid_argument("Client ID cannot be empty");
    }
    if (getActiveOrdersCountForClient(clientId) >= MAX_ACTIVE_ORDERS_PER_CLIENT) {
        throw std::runtime_error("OrderManager: client '" + clientId +
            "' reached active orders limit (" +
            std::to_string(MAX_ACTIVE_ORDERS_PER_CLIENT) + ")");
    }

    int assignedId = nextOrderId_++;
    auto order = std::make_shared<Order>(assignedId, clientId, region);
    order->subscribe(this);

    orders_.emplace(assignedId, order);
    uniqueClients_.insert(clientId);

    if (logger_) {
        logger_->log(LogEvent(
            LogLevel::INFO,
            "ORDER",
            "Order #" + std::to_string(assignedId) + " created for client '" +
            clientId + "' (region=" + region + ", status=Pending)"
        ));
    }

    return order;
}

std::shared_ptr<Order> OrderManager::findOrderById(int orderId) const {
    auto it = orders_.find(orderId);
    if (it == orders_.end()) {
        return nullptr;
    }
    return it->second;
}

void OrderManager::onOrderStatusChanged(const OrderStatusChangedEvent& event) {
    std::int64_t amountKopecks = Lab1Adapter::priceToKopecks(event.orderTotal);

    if (event.newStatus == OrderStatus::Paid) {
        grossRevenueKopecks_ += amountKopecks;
    }
    else if (event.oldStatus == OrderStatus::Paid && event.newStatus == OrderStatus::Cancelled) {
        refundsKopecks_ += amountKopecks;
    }

    if (logger_) {
        std::ostringstream msg;
        msg << "Order #" << event.orderId << " (client '" << event.clientId << "'): "
            << orderStatusToString(event.oldStatus) << " -> "
            << orderStatusToString(event.newStatus);

        auto order = findOrderById(event.orderId);
        if (order) {
            msg << " | " << *order; // Используем перегруженный operator<< для Order
        }
        logger_->log(LogEvent(LogLevel::INFO, "ORDER", msg.str()));
    }
}

int OrderManager::getTotalOrdersCount() const {
    return static_cast<int>(orders_.size());
}

int OrderManager::getUniqueClientsCount() const {
    return static_cast<int>(uniqueClients_.size());
}

int OrderManager::getActiveOrdersCountForClient(const std::string& clientId) const {
    int activeCount = 0;
    for (const auto& pair : orders_) {
        const auto& order = pair.second;
        if (order->getClientId() == clientId && isOrderActive(order->getStatus())) {
            ++activeCount;
        }
    }
    return activeCount;
}

Price OrderManager::getGrossRevenue() const {
    return Lab1Adapter::kopecksToPrice(grossRevenueKopecks_);
}

Price OrderManager::getTotalRefunds() const {
    return Lab1Adapter::kopecksToPrice(refundsKopecks_);
}

Price OrderManager::getTotalRevenue() const {
    return Lab1Adapter::kopecksToPrice(grossRevenueKopecks_ - refundsKopecks_);
}