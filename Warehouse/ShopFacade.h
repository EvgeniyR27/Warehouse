#pragma once
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "ShopMediator.h"
#include "Logging.h"

class ShopFacade {
private:
    std::shared_ptr<LoggingProxy> logger_;
    ShopMediator mediator_;
    int nextOrderIdToInspect_ = 1;

    void logUserAction(const std::string& action) const;
    void logError(const std::string& errorMsg) const;

public:
    ShopFacade();

    ShopMediator& getMediator() { return mediator_; }
    std::shared_ptr<LoggingProxy> getLogger() const { return logger_; }

    // Управление подсистемой логирования через LoggingProxy
    std::string setLogger(const std::string& loggerType, const std::string& filename = "shop_logs.txt");
    std::string setFormat(const std::string& formatType);

    // Операции управления товарами и складами
    std::string addProduct(const std::string& type,
        int id,
        const std::string& name,
        double priceRubles,
        int quantity,
        double weightKg,
        const std::string& warehouseName = "Main");

    std::string updateProductPrice(int productId,
        double newPriceRubles,
        const std::string& warehouseName = "Main");

    std::string updateProductStock(int productId,
        int signedDelta,
        const std::string& warehouseName = "Main");

    std::string transferProduct(int productId,
        int quantity,
        const std::string& fromWarehouse,
        const std::string& toWarehouse);

    std::string removeProduct(int productId,
        const std::string& warehouseName = "Main");

    // Операции управления заказами
    std::string createOrder(const std::string& clientId,
        const std::vector<std::pair<int, int>>& items,
        const std::string& deliveryType,
        const std::string& region = "Moscow",
        const std::string& discountCode = "none",
        const std::string& warehouseName = "Main");

    std::string confirmPayment(int orderId);
    std::string shipOrder(int orderId);
    std::string deliverOrder(int orderId);
    std::string cancelOrder(int orderId);

    // Информационные запросы
    std::string showProducts(const std::string& warehouseName = "") const;
    std::string showOrders() const;
    std::string showStatistics() const;
    std::string getHelp() const;
};