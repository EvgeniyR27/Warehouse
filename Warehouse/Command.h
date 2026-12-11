#pragma once
#include <string>
#include <utility>
#include <vector>
#include "ShopFacade.h"

class ICommand {
public:
    virtual ~ICommand() = default;
    virtual std::string execute(ShopFacade& facade) = 0;
};

class SetLoggerCommand : public ICommand {
private:
    std::string loggerType_;
    std::string filename_;

public:
    SetLoggerCommand(std::string loggerType, std::string filename = "shop_logs.txt");
    std::string execute(ShopFacade& facade) override;
};

class SetFormatCommand : public ICommand {
private:
    std::string formatType_;

public:
    explicit SetFormatCommand(std::string formatType);
    std::string execute(ShopFacade& facade) override;
};

class AddProductCommand : public ICommand {
private:
    std::string type_;
    int id_;
    std::string name_;
    double priceRubles_;
    int quantity_;
    double weightKg_;
    std::string warehouseName_;

public:
    AddProductCommand(std::string type, int id, std::string name,
        double priceRubles, int quantity, double weightKg,
        std::string warehouseName);
    std::string execute(ShopFacade& facade) override;
};

class UpdatePriceCommand : public ICommand {
private:
    int productId_;
    double newPriceRubles_;
    std::string warehouseName_;

public:
    UpdatePriceCommand(int productId, double newPriceRubles, std::string warehouseName);
    std::string execute(ShopFacade& facade) override;
};

class UpdateStockCommand : public ICommand {
private:
    int productId_;
    int signedDelta_;
    std::string warehouseName_;

public:
    UpdateStockCommand(int productId, int signedDelta, std::string warehouseName);
    std::string execute(ShopFacade& facade) override;
};

class TransferProductCommand : public ICommand {
private:
    int productId_;
    int quantity_;
    std::string fromWarehouse_;
    std::string toWarehouse_;

public:
    TransferProductCommand(int productId, int quantity,
        std::string fromWarehouse, std::string toWarehouse);
    std::string execute(ShopFacade& facade) override;
};

class RemoveProductCommand : public ICommand {
private:
    int productId_;
    std::string warehouseName_;

public:
    RemoveProductCommand(int productId, std::string warehouseName);
    std::string execute(ShopFacade& facade) override;
};

class CreateOrderCommand : public ICommand {
private:
    std::string clientId_;
    std::vector<std::pair<int, int>> items_;
    std::string deliveryType_;
    std::string region_;
    std::string discountCode_;
    std::string warehouseName_;

public:
    CreateOrderCommand(std::string clientId,
        std::vector<std::pair<int, int>> items,
        std::string deliveryType,
        std::string region,
        std::string discountCode,
        std::string warehouseName);
    std::string execute(ShopFacade& facade) override;
};

class ConfirmPaymentCommand : public ICommand {
private:
    int orderId_;

public:
    explicit ConfirmPaymentCommand(int orderId);
    std::string execute(ShopFacade& facade) override;
};

class ShipOrderCommand : public ICommand {
private:
    int orderId_;

public:
    explicit ShipOrderCommand(int orderId);
    std::string execute(ShopFacade& facade) override;
};

class DeliverOrderCommand : public ICommand {
private:
    int orderId_;

public:
    explicit DeliverOrderCommand(int orderId);
    std::string execute(ShopFacade& facade) override;
};

class CancelOrderCommand : public ICommand {
private:
    int orderId_;

public:
    explicit CancelOrderCommand(int orderId);
    std::string execute(ShopFacade& facade) override;
};

class ShowProductsCommand : public ICommand {
private:
    std::string warehouseName_;

public:
    explicit ShowProductsCommand(std::string warehouseName = "");
    std::string execute(ShopFacade& facade) override;
};

class ShowOrdersCommand : public ICommand {
public:
    std::string execute(ShopFacade& facade) override;
};

class ShowStatisticsCommand : public ICommand {
public:
    std::string execute(ShopFacade& facade) override;
};

class HelpCommand : public ICommand {
public:
    std::string execute(ShopFacade& facade) override;
};