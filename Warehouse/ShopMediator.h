#pragma once

#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "Delivery.h"
#include "Discount.h"
#include "Logging.h"
#include "OrderManager.h"
#include "ShopMemento.h"
#include "WarehouseStorage.h"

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
    std::unordered_map<int, std::string> orderDeliveryTypes_;
    std::unordered_map<int, std::string> orderDiscountCodes_;

    std::shared_ptr<DeliveryProxy> resolveDeliveryProxy(const std::string& deliveryType) const;
    static void applyDiscountPreset(Order& order, const std::string& discountCode);

public:
    explicit ShopMediator(std::shared_ptr<LoggingProxy> logger = std::make_shared<LoggingProxy>());

    void setLogger(std::shared_ptr<LoggingProxy> logger);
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

    std::shared_ptr<Order> createOrderWithGlobalDiscounts(
        const std::string& clientId,
        const std::vector<std::pair<int, int>>& items,
        const std::string& deliveryType,
        const std::string& region,
        const std::string& discountCode,
        const std::string& warehouseName,
        const std::vector<DiscountData>& globalDiscounts);

    void confirmPayment(int orderId) override;
    void shipOrder(int orderId) override;
    void deliverOrder(int orderId) override;
    void cancelOrder(int orderId) override;

    // Memento (ËÐ ¹5)
    void exportWarehousesState(std::vector<ProductData>& outProducts,
        std::vector<WarehouseStockData>& outStock) const;
    std::vector<OrderData> exportOrdersState() const;
    void restoreFullState(const ShopMemento& memento);
    void rebindAndNotifyObservers();
};