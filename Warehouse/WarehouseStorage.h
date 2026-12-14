#pragma once

#include "Lab1Adapter.h"
#include "Logging.h"
#include "OrderItem.h"
#include "Product.h"
#include "ShopMemento.h"
#include "Warehouse.h"

#include <map>
#include <memory>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

struct StoredProductRecord {
    std::shared_ptr<Product> product;
    std::string category;
    std::string manufacturer;
    std::string baseCharacteristics;
    int reservedQuantity = 0;
};

class WarehouseStorage {
public:
    explicit WarehouseStorage(std::string warehouseName, std::shared_ptr<ILogger> logger = nullptr);

    void setLogger(std::shared_ptr<ILogger> logger);
    const std::string& getName() const noexcept;

    int addProduct(const std::string& category,
        const std::string& name,
        double price,
        int quantity,
        double weight = 0.2,
        const std::string& manufacturer = "Generic",
        const std::string& baseCharacteristics = "Standard");

    void updatePrice(int productId, double newPrice, const std::string& actor = "admin");
    void updateStock(int productId, int delta);
    void removeProduct(int productId);

    void reserveItems(const std::vector<std::pair<int, int>>& items);
    void releaseReservation(const std::vector<std::pair<int, int>>& items);
    void releaseReservation(const std::vector<OrderItem>& items);
    void commitShipment(const std::vector<std::pair<int, int>>& items);
    void commitShipment(const std::vector<OrderItem>& items);
    void transferTo(WarehouseStorage& target, int productId, int quantity);

    bool hasProduct(int productId) const;
    const Product& getProduct(int productId) const;
    const StoredProductRecord& getRecord(int productId) const;
    int getAvailableQuantity(int productId) const;
    int getTotalPhysicalQuantity() const;
    double calculateItemsWeight(const std::vector<std::pair<int, int>>& items) const;

    // Сериализация и восстановление (ЛР №5)
    void exportState(std::vector<ProductData>& outProducts,
        std::vector<WarehouseStockData>& outStock) const;
    void clearAll();
    void restoreProductAndStock(const ProductData& pData, int quantity, int reservedQuantity);

    friend std::ostream& operator<<(std::ostream& os, const WarehouseStorage& storage);

private:
    std::string warehouseName_;
    std::shared_ptr<ILogger> logger_;
    Warehouse lab1Warehouse_;
    std::map<int, StoredProductRecord> items_;

    static int nextProductId_;

    static std::shared_ptr<Product> makeConcreteProduct(const std::string& category,
        int id,
        const std::string& name,
        double price,
        int quantity,
        double weight);
    void syncLab1Warehouse();
    void writeLog(LogLevel level, const std::string& source, const std::string& message) const;
};