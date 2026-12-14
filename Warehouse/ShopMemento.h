#pragma once

#include <string>
#include <vector>

struct ProductData {
    int id = 0;
    std::string name;
    std::string category;
    double price = 0.0;
    double weight = 0.0;
    std::string manufacturer;
    std::string baseCharacteristics;
};

struct WarehouseStockData {
    std::string warehouseId;
    int productId = 0;
    int quantity = 0;
    int reservedQuantity = 0;
};

struct OrderItemData {
    int productId = 0;
    std::string productName;
    double priceAtOrder = 0.0;
    double unitWeight = 0.0;
    int quantity = 0;
};

struct OrderData {
    int id = 0;
    std::string customer;
    std::vector<OrderItemData> items;
    std::string status;
    std::string deliveryType;
    std::string region;
    std::string warehouseName = "Main";
    double deliveryCost = 0.0;
    double totalAmount = 0.0;
    std::vector<std::string> appliedDiscounts;
    std::string createdAt;
};

struct DiscountData {
    std::string type;
    double percent = 0.0;
    double cashbackRate = 0.0;
    bool isActive = false;
    std::string validUntil;
};

struct ShopSettingsData {
    int maxActiveOrders = 5;
    int warehouseLoadLimit = 1000;
    std::string defaultDeliveryType = "courier";
    std::string region = "Moscow";
    double vatRate = 0.20;
};

class ShopMemento {
public:
    ShopMemento() = default;

    ShopMemento(std::vector<ProductData> productsData,
        std::vector<WarehouseStockData> warehouseStock,
        std::vector<OrderData> ordersData,
        std::vector<DiscountData> activeDiscounts,
        ShopSettingsData shopSettings,
        int version = 1,
        std::string checksum = "");

    const std::vector<ProductData>& getProductsData() const noexcept;
    const std::vector<WarehouseStockData>& getWarehouseStock() const noexcept;
    const std::vector<OrderData>& getOrdersData() const noexcept;
    const std::vector<DiscountData>& getActiveDiscounts() const noexcept;
    const ShopSettingsData& getShopSettings() const noexcept;
    int getVersion() const noexcept;
    const std::string& getChecksum() const noexcept;

    void setChecksum(std::string checksum);

private:
    std::vector<ProductData> productsData_;
    std::vector<WarehouseStockData> warehouseStock_;
    std::vector<OrderData> ordersData_;
    std::vector<DiscountData> activeDiscounts_;
    ShopSettingsData shopSettings_;
    int version_ = 1;
    std::string checksum_;
};