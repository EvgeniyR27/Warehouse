#pragma once

#include "FileValidator.h"
#include "Logging.h"
#include "ShopLoader.h"
#include "ShopMediator.h"
#include "ShopMemento.h"
#include "ShopSaver.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

class ShopFacade {
public:
    ShopFacade();

    // Управление логированием (ЛР №4)
    void setLogger(const std::string& type, const std::string& filename = "shop_logs.txt");
    void setFormat(const std::string& format);
    std::shared_ptr<LoggingProxy> getLogger() const noexcept;
    ShopMediator& getMediator() noexcept;
    const ShopMediator& getMediator() const noexcept;

    // Управление товарами и складом
    int addProduct(const std::string& category,
        const std::string& name,
        double price,
        int quantity,
        double weight = 0.2,
        const std::string& warehouse = "Main",
        const std::string& manufacturer = "Generic",
        const std::string& baseCharacteristics = "Standard");

    void updateProductPrice(int productId, double newPrice, const std::string& warehouse = "Main");
    void updateProductStock(int productId, int delta, const std::string& warehouse = "Main");
    void removeProduct(int productId, const std::string& warehouse = "Main");
    void transferProduct(int productId, int quantity, const std::string& fromWarehouse, const std::string& toWarehouse);

    // Управление заказами и акциями
    int createOrder(const std::string& customer,
        const std::vector<std::pair<int, int>>& items,
        const std::string& deliveryType = "",
        const std::string& region = "",
        const std::string& discountType = "none",
        const std::string& warehouse = "Main");

    void confirmPayment(int orderId);
    void shipOrder(int orderId);
    void deliverOrder(int orderId);
    void cancelOrder(int orderId);
    void activateDiscount(const std::string& type, double value = 0.0, const std::string& validUntil = "2026-12-31");

    // Просмотр состояния
    void showProducts(const std::string& warehouse = "") const;
    void showOrders() const;
    void showStatus() const;
    void showStatistics() const;

    // Паттерн Memento и сериализация (ЛР №5)
    ShopMemento createMemento() const;
    void restore(const ShopMemento& memento);
    void notifyObservers();

    void saveShop(const std::string& filename);
    void loadShop(const std::string& filename);

private:
    std::shared_ptr<LoggingProxy> logger_;
    ShopMediator mediator_;
    std::vector<DiscountData> activeDiscounts_;
    ShopSettingsData settings_;

    void logUserCommand(const std::string& text) const;
    void logError(const std::string& text) const;
};

using ShopSystem = ShopFacade;