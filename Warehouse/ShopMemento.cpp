#include "ShopMemento.h"
#include <utility>

ShopMemento::ShopMemento(std::vector<ProductData> productsData,
    std::vector<WarehouseStockData> warehouseStock,
    std::vector<OrderData> ordersData,
    std::vector<DiscountData> activeDiscounts,
    ShopSettingsData shopSettings,
    int version,
    std::string checksum)
    : productsData_(std::move(productsData)),
    warehouseStock_(std::move(warehouseStock)),
    ordersData_(std::move(ordersData)),
    activeDiscounts_(std::move(activeDiscounts)),
    shopSettings_(std::move(shopSettings)),
    version_(version),
    checksum_(std::move(checksum)) {
}

const std::vector<ProductData>& ShopMemento::getProductsData() const noexcept {
    return productsData_;
}

const std::vector<WarehouseStockData>& ShopMemento::getWarehouseStock() const noexcept {
    return warehouseStock_;
}

const std::vector<OrderData>& ShopMemento::getOrdersData() const noexcept {
    return ordersData_;
}

const std::vector<DiscountData>& ShopMemento::getActiveDiscounts() const noexcept {
    return activeDiscounts_;
}

const ShopSettingsData& ShopMemento::getShopSettings() const noexcept {
    return shopSettings_;
}

int ShopMemento::getVersion() const noexcept {
    return version_;
}

const std::string& ShopMemento::getChecksum() const noexcept {
    return checksum_;
}

void ShopMemento::setChecksum(std::string checksum) {
    checksum_ = std::move(checksum);
}