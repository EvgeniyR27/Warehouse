#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include "Order.h"
#include "OrderObserver.h"
#include "Logging.h"

class OrderManager : public IOrderObserver {
public:
    static constexpr int MAX_ACTIVE_ORDERS_PER_CLIENT = 5;

private:
    int nextOrderId_ = 1;
    std::unordered_map<int, std::shared_ptr<Order>> orders_;
    std::unordered_set<std::string> uniqueClients_;
    std::int64_t grossRevenueKopecks_ = 0;
    std::int64_t refundsKopecks_ = 0;
    std::shared_ptr<ILogger> logger_;

    static bool isOrderActive(OrderStatus status);

public:
    OrderManager() = default;

    void setLogger(std::shared_ptr<ILogger> logger) { logger_ = std::move(logger); }

    std::shared_ptr<Order> createOrder(const std::string& clientId, const std::string& region);
    std::shared_ptr<Order> findOrderById(int orderId) const;

    void onOrderStatusChanged(const OrderStatusChangedEvent& event) override;

    int getTotalOrdersCount() const;
    int getUniqueClientsCount() const;
    int getActiveOrdersCountForClient(const std::string& clientId) const;

    Price getGrossRevenue() const;
    Price getTotalRefunds() const;
    Price getTotalRevenue() const;
};