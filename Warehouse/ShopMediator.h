#pragma once
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include "WarehouseStorage.h"
#include "OrderManager.h"
#include "Delivery.h"
#include "Discount.h"
#include "Logging.h"

class IShopMediator {
public:
    virtual ~IShopMediator() = default;

    virtual std::shared_ptr<Order> createOrder(
        const std::string& clientId,
        const std::vector<std::pair<int, int>>& items,
        const std::string& deliveryType,
        const std::string& region,
        const std::string& discountCode,
        const std::string& warehouseName) = 0;

    virtual void confirmPayment(int orderId) = 0;
    virtual void shipOrder(int orderId) = 0;
    virtual void deliverOrder(int orderId) = 0;
    virtual void cancelOrder(int orderId) = 0;
};

class ShopMediator : public IShopMediator {
private:
    std::shared_ptr<LoggingProxy> logger_;
    std::unordered_map<std::string, std::shared_ptr<WarehouseStorage>> warehouses_;
    OrderManager orderManager_;

    std::shared_ptr<DeliveryProxy> courierProxy_;
    std::shared_ptr<DeliveryProxy> pickupProxy_;
    std::shared_ptr<DeliveryProxy> postProxy_;

    std::unordered_map<int, std::string> orderWarehouses_;
    std::unordered_map<int, std::shared_ptr<DeliveryProxy>> orderDeliveries_;

    std::shared_ptr<DeliveryProxy> resolveDeliveryProxy(const std::string& deliveryType) const;
    static void applyDiscountPreset(Order& order, const std::string& discountCode);

public:
    explicit ShopMediator(std::shared_ptr<LoggingProxy> logger = std::make_shared<LoggingProxy>());

    std::shared_ptr<LoggingProxy> getLogger() const { return logger_; }

    WarehouseStorage& getWarehouse(const std::string& warehouseName = "Main");
    const WarehouseStorage& getWarehouse(const std::string& warehouseName = "Main") const;
    std::vector<std::string> getWarehouseNames() const;

    OrderManager& getOrderManager();
    const OrderManager& getOrderManager() const;

    std::shared_ptr<DeliveryProxy> getCourierProxy() const { return courierProxy_; }
    std::shared_ptr<DeliveryProxy> getPickupProxy() const { return pickupProxy_; }
    std::shared_ptr<DeliveryProxy> getPostProxy() const { return postProxy_; }

    std::shared_ptr<Order> createOrder(
        const std::string& clientId,
        const std::vector<std::pair<int, int>>& items,
        const std::string& deliveryType,
        const std::string& region,
        const std::string& discountCode,
        const std::string& warehouseName) override;

    void confirmPayment(int orderId) override;
    void shipOrder(int orderId) override;
    void deliverOrder(int orderId) override;
    void cancelOrder(int orderId) override;
};