#include "Command.h"
#include <utility>

SetLoggerCommand::SetLoggerCommand(std::string loggerType, std::string filename)
    : loggerType_(std::move(loggerType)),
    filename_(std::move(filename)) {
}

std::string SetLoggerCommand::execute(ShopFacade& facade) {
    return facade.setLogger(loggerType_, filename_);
}

SetFormatCommand::SetFormatCommand(std::string formatType)
    : formatType_(std::move(formatType)) {
}

std::string SetFormatCommand::execute(ShopFacade& facade) {
    return facade.setFormat(formatType_);
}

AddProductCommand::AddProductCommand(std::string type, int id, std::string name,
    double priceRubles, int quantity, double weightKg,
    std::string warehouseName)
    : type_(std::move(type)),
    id_(id),
    name_(std::move(name)),
    priceRubles_(priceRubles),
    quantity_(quantity),
    weightKg_(weightKg),
    warehouseName_(std::move(warehouseName)) {
}

std::string AddProductCommand::execute(ShopFacade& facade) {
    return facade.addProduct(type_, id_, name_, priceRubles_, quantity_, weightKg_, warehouseName_);
}

UpdatePriceCommand::UpdatePriceCommand(int productId, double newPriceRubles, std::string warehouseName)
    : productId_(productId),
    newPriceRubles_(newPriceRubles),
    warehouseName_(std::move(warehouseName)) {
}

std::string UpdatePriceCommand::execute(ShopFacade& facade) {
    return facade.updateProductPrice(productId_, newPriceRubles_, warehouseName_);
}

UpdateStockCommand::UpdateStockCommand(int productId, int signedDelta, std::string warehouseName)
    : productId_(productId),
    signedDelta_(signedDelta),
    warehouseName_(std::move(warehouseName)) {
}

std::string UpdateStockCommand::execute(ShopFacade& facade) {
    return facade.updateProductStock(productId_, signedDelta_, warehouseName_);
}

TransferProductCommand::TransferProductCommand(int productId, int quantity,
    std::string fromWarehouse, std::string toWarehouse)
    : productId_(productId),
    quantity_(quantity),
    fromWarehouse_(std::move(fromWarehouse)),
    toWarehouse_(std::move(toWarehouse)) {
}

std::string TransferProductCommand::execute(ShopFacade& facade) {
    return facade.transferProduct(productId_, quantity_, fromWarehouse_, toWarehouse_);
}

RemoveProductCommand::RemoveProductCommand(int productId, std::string warehouseName)
    : productId_(productId),
    warehouseName_(std::move(warehouseName)) {
}

std::string RemoveProductCommand::execute(ShopFacade& facade) {
    return facade.removeProduct(productId_, warehouseName_);
}

CreateOrderCommand::CreateOrderCommand(std::string clientId,
    std::vector<std::pair<int, int>> items,
    std::string deliveryType,
    std::string region,
    std::string discountCode,
    std::string warehouseName)
    : clientId_(std::move(clientId)),
    items_(std::move(items)),
    deliveryType_(std::move(deliveryType)),
    region_(std::move(region)),
    discountCode_(std::move(discountCode)),
    warehouseName_(std::move(warehouseName)) {
}

std::string CreateOrderCommand::execute(ShopFacade& facade) {
    return facade.createOrder(clientId_, items_, deliveryType_, region_, discountCode_, warehouseName_);
}

ConfirmPaymentCommand::ConfirmPaymentCommand(int orderId)
    : orderId_(orderId) {
}

std::string ConfirmPaymentCommand::execute(ShopFacade& facade) {
    return facade.confirmPayment(orderId_);
}

ShipOrderCommand::ShipOrderCommand(int orderId)
    : orderId_(orderId) {
}

std::string ShipOrderCommand::execute(ShopFacade& facade) {
    return facade.shipOrder(orderId_);
}

DeliverOrderCommand::DeliverOrderCommand(int orderId)
    : orderId_(orderId) {
}

std::string DeliverOrderCommand::execute(ShopFacade& facade) {
    return facade.deliverOrder(orderId_);
}

CancelOrderCommand::CancelOrderCommand(int orderId)
    : orderId_(orderId) {
}

std::string CancelOrderCommand::execute(ShopFacade& facade) {
    return facade.cancelOrder(orderId_);
}

ShowProductsCommand::ShowProductsCommand(std::string warehouseName)
    : warehouseName_(std::move(warehouseName)) {
}

std::string ShowProductsCommand::execute(ShopFacade& facade) {
    return facade.showProducts(warehouseName_);
}

std::string ShowOrdersCommand::execute(ShopFacade& facade) {
    return facade.showOrders();
}

std::string ShowStatisticsCommand::execute(ShopFacade& facade) {
    return facade.showStatistics();
}

std::string HelpCommand::execute(ShopFacade& facade) {
    return facade.getHelp();
}