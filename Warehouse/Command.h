#pragma once

#include <string>
#include <utility>
#include <vector>

class ShopFacade;

class Command {
public:
    virtual ~Command() = default;
    virtual void execute(ShopFacade& facade) = 0;
};

// --- Команды логирования (ЛР №4) ---

class SetLoggerCommand : public Command {
public:
    explicit SetLoggerCommand(std::string type, std::string filename = "shop_logs.txt");
    void execute(ShopFacade& facade) override;

private:
    std::string type_;
    std::string filename_;
};

class SetFormatCommand : public Command {
public:
    explicit SetFormatCommand(std::string format);
    void execute(ShopFacade& facade) override;

private:
    std::string format_;
};

// --- Команды сериализации (ЛР №5) ---

class SaveShopCommand : public Command {
public:
    explicit SaveShopCommand(std::string filename);
    void execute(ShopFacade& facade) override;

private:
    std::string filename_;
};

class LoadShopCommand : public Command {
public:
    explicit LoadShopCommand(std::string filename);
    void execute(ShopFacade& facade) override;

private:
    std::string filename_;
};

// --- Команды управления товарами и складом ---

class AddProductCommand : public Command {
public:
    AddProductCommand(std::string category,
        std::string name,
        double price,
        int quantity,
        double weight = 0.2,
        std::string warehouse = "Main",
        std::string manufacturer = "Generic",
        std::string baseCharacteristics = "Standard");
    void execute(ShopFacade& facade) override;

private:
    std::string category_;
    std::string name_;
    double price_;
    int quantity_;
    double weight_;
    std::string warehouse_;
    std::string manufacturer_;
    std::string baseCharacteristics_;
};

class SetPriceCommand : public Command {
public:
    SetPriceCommand(int productId, double newPrice, std::string warehouse = "Main");
    void execute(ShopFacade& facade) override;

private:
    int productId_;
    double newPrice_;
    std::string warehouse_;
};

class UpdateStockCommand : public Command {
public:
    UpdateStockCommand(int productId, int delta, std::string warehouse = "Main");
    void execute(ShopFacade& facade) override;

private:
    int productId_;
    int delta_;
    std::string warehouse_;
};

class RemoveProductCommand : public Command {
public:
    RemoveProductCommand(int productId, std::string warehouse = "Main");
    void execute(ShopFacade& facade) override;

private:
    int productId_;
    std::string warehouse_;
};

class TransferProductCommand : public Command {
public:
    TransferProductCommand(int productId,
        int quantity,
        std::string fromWarehouse,
        std::string toWarehouse);
    void execute(ShopFacade& facade) override;

private:
    int productId_;
    int quantity_;
    std::string fromWarehouse_;
    std::string toWarehouse_;
};

// --- Команды заказов и акций ---

class CreateOrderCommand : public Command {
public:
    CreateOrderCommand(std::string customer,
        std::vector<std::pair<int, int>> items,
        std::string deliveryType = "courier",
        std::string region = "Moscow",
        std::string discountType = "none",
        std::string warehouse = "Main");
    void execute(ShopFacade& facade) override;

private:
    std::string customer_;
    std::vector<std::pair<int, int>> items_;
    std::string deliveryType_;
    std::string region_;
    std::string discountType_;
    std::string warehouse_;
};

class ConfirmPaymentCommand : public Command {
public:
    explicit ConfirmPaymentCommand(int orderId);
    void execute(ShopFacade& facade) override;

private:
    int orderId_;
};

class ShipOrderCommand : public Command {
public:
    explicit ShipOrderCommand(int orderId);
    void execute(ShopFacade& facade) override;

private:
    int orderId_;
};

class DeliverOrderCommand : public Command {
public:
    explicit DeliverOrderCommand(int orderId);
    void execute(ShopFacade& facade) override;

private:
    int orderId_;
};

class CancelOrderCommand : public Command {
public:
    explicit CancelOrderCommand(int orderId);
    void execute(ShopFacade& facade) override;

private:
    int orderId_;
};

class ActivateDiscountCommand : public Command {
public:
    ActivateDiscountCommand(std::string type,
        double value = 0.0,
        std::string validUntil = "2026-12-31");
    void execute(ShopFacade& facade) override;

private:
    std::string type_;
    double value_;
    std::string validUntil_;
};

// --- Команды просмотра состояния ---

class ShowProductsCommand : public Command {
public:
    explicit ShowProductsCommand(std::string warehouse = "");
    void execute(ShopFacade& facade) override;

private:
    std::string warehouse_;
};

class ShowOrdersCommand : public Command {
public:
    void execute(ShopFacade& facade) override;
};

class ShowStatusCommand : public Command {
public:
    explicit ShowStatusCommand(bool detailed = false);
    void execute(ShopFacade& facade) override;

private:
    bool detailed_;
};