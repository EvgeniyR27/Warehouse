#pragma once

#include "Logging.h"
#include "Order.h"
#include "OrderObserver.h"
#include "ShopMemento.h"

#include <memory>
#include <string>
#include <vector>

class OrderManager : public IOrderObserver {
public:
    explicit OrderManager(std::shared_ptr<ILogger> logger = nullptr, int maxActiveOrders = 5);

    void setLogger(std::shared_ptr<ILogger> logger);
    void setMaxActiveOrders(int maxActiveOrders);
    int getMaxActiveOrders() const noexcept;

    std::shared_ptr<Order> createOrder(const std::string& clientId, const std::string& region = "Moscow");
    std::shared_ptr<Order> findOrderById(int orderId) const;
    const std::vector<std::shared_ptr<Order>>& getAllOrders() const noexcept;

    int countActiveOrdersForCustomer(const std::string& customer) const;
    int countTotalActiveOrders() const;
    double calculatePaidRevenue() const;

    // IOrderObserver (ËÐ ¹2-4)
    void onOrderStatusChanged(const OrderStatusChangedEvent& event) override;

    // Memento (ËÐ ¹5)
    std::vector<OrderData> exportOrders(
        const std::unordered_map<int, std::string>& orderDeliveryTypes,
        const std::unordered_map<int, std::string>& orderDiscountCodes,
        const std::unordered_map<int, std::string>& orderWarehouses) const;

    void clearOrders();
    void registerRestoredOrder(std::shared_ptr<Order> order);
    void rebindObservers();

    static OrderStatus stringToStatus(const std::string& str);

private:
    std::shared_ptr<ILogger> logger_;
    std::vector<std::shared_ptr<Order>> orders_;
    int maxActiveOrders_ = 5;
    int nextOrderId_ = 1;

    void writeLog(LogLevel level, const std::string& source, const std::string& message) const;
};