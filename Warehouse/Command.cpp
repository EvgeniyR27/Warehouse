#include "Command.h"
#include "ShopFacade.h"

#include <utility>

SetLoggerCommand::SetLoggerCommand(std::string type, std::string filename)
    : type_(std::move(type)), filename_(std::move(filename)) {
}

void SetLoggerCommand::execute(ShopFacade& facade) {
    facade.setLogger(type_, filename_);
}

SetFormatCommand::SetFormatCommand(std::string format)
    : format_(std::move(format)) {
}

void SetFormatCommand::execute(ShopFacade& facade) {
    facade.setFormat(format_);
}

SaveShopCommand::SaveShopCommand(std::string filename)
    : filename_(std::move(filename)) {
}

void SaveShopCommand::execute(ShopFacade& facade) {
    facade.saveShop(filename_);
}

LoadShopCommand::LoadShopCommand(std::string filename)
    : filename_(std::move(filename)) {
}

void LoadShopCommand::execute(ShopFacade& facade) {
    facade.loadShop(filename_);
}

AddProductCommand::AddProductCommand(std::string category,
    std::string name,
    double price,
    int quantity,
    double weight,
    std::string warehouse,
    std::string manufacturer,
    std::string baseCharacteristics)
    : category_(std::move(category)),
    name_(std::move(name)),
    price_(price),
    quantity_(quantity),
    weight_(weight),
    warehouse_(std::move(warehouse)),
    manufacturer_(std::move(manufacturer)),
    baseCharacteristics_(std::move(baseCharacteristics)) {
}

void AddProductCommand::execute(ShopFacade& facade) {
    facade.addProduct(category_, name_, price_, quantity_, weight_,
        warehouse_, manufacturer_, baseCharacteristics_);
}

SetPriceCommand::SetPriceCommand(int productId, double newPrice, std::string warehouse)
    : productId_(productId), newPrice_(newPrice), warehouse_(std::move(warehouse)) {
}

void SetPriceCommand::execute(ShopFacade& facade) {
    facade.updateProductPrice(productId_, newPrice_, warehouse_);
}

UpdateStockCommand::UpdateStockCommand(int productId, int delta, std::string warehouse)
    : productId_(productId), delta_(delta), warehouse_(std::move(warehouse)) {
}

void UpdateStockCommand::execute(ShopFacade& facade) {
    facade.updateProductStock(productId_, delta_, warehouse_);
}

RemoveProductCommand::RemoveProductCommand(int productId, std::string warehouse)
    : productId_(productId), warehouse_(std::move(warehouse)) {
}

void RemoveProductCommand::execute(ShopFacade& facade) {
    facade.removeProduct(productId_, warehouse_);
}

TransferProductCommand::TransferProductCommand(int productId,
    int quantity,
    std::string fromWarehouse,
    std::string toWarehouse)
    : productId_(productId),
    quantity_(quantity),
    fromWarehouse_(std::move(fromWarehouse)),
    toWarehouse_(std::move(toWarehouse)) {
}

void TransferProductCommand::execute(ShopFacade& facade) {
    facade.transferProduct(productId_, quantity_, fromWarehouse_, toWarehouse_);
}

CreateOrderCommand::CreateOrderCommand(std::string customer,
    std::vector<std::pair<int, int>> items,
    std::string deliveryType,
    std::string region,
    std::string discountType,
    std::string warehouse)
    : customer_(std::move(customer)),
    items_(std::move(items)),
    deliveryType_(std::move(deliveryType)),
    region_(std::move(region)),
    discountType_(std::move(discountType)),
    warehouse_(std::move(warehouse)) {
}

void CreateOrderCommand::execute(ShopFacade& facade) {
    facade.createOrder(customer_, items_, deliveryType_, region_, discountType_, warehouse_);
}

ConfirmPaymentCommand::ConfirmPaymentCommand(int orderId)
    : orderId_(orderId) {
}

void ConfirmPaymentCommand::execute(ShopFacade& facade) {
    facade.confirmPayment(orderId_);
}

ShipOrderCommand::ShipOrderCommand(int orderId)
    : orderId_(orderId) {
}

void ShipOrderCommand::execute(ShopFacade& facade) {
    facade.shipOrder(orderId_);
}

DeliverOrderCommand::DeliverOrderCommand(int orderId)
    : orderId_(orderId) {
}

void DeliverOrderCommand::execute(ShopFacade& facade) {
    facade.deliverOrder(orderId_);
}

CancelOrderCommand::CancelOrderCommand(int orderId)
    : orderId_(orderId) {
}

void CancelOrderCommand::execute(ShopFacade& facade) {
    facade.cancelOrder(orderId_);
}

ActivateDiscountCommand::ActivateDiscountCommand(std::string type,
    double value,
    std::string validUntil)
    : type_(std::move(type)),
    value_(value),
    validUntil_(std::move(validUntil)) {
}

void ActivateDiscountCommand::execute(ShopFacade& facade) {
    facade.activateDiscount(type_, value_, validUntil_);
}

ShowProductsCommand::ShowProductsCommand(std::string warehouse)
    : warehouse_(std::move(warehouse)) {
}

void ShowProductsCommand::execute(ShopFacade& facade) {
    facade.showProducts(warehouse_);
}

void ShowOrdersCommand::execute(ShopFacade& facade) {
    facade.showOrders();
}

ShowStatusCommand::ShowStatusCommand(bool detailed)
    : detailed_(detailed) {
}

void ShowStatusCommand::execute(ShopFacade& facade) {
    if (detailed_) {
        facade.showStatistics();
    }
    else {
        facade.showStatus();
    }
}