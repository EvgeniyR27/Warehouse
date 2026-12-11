#pragma once
#include <memory>
#include <ostream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include "Lab1Adapter.h"
#include "ProductFactory.h"
#include "OrderItem.h"
#include "Logging.h"

struct StockRecord {
    std::unique_ptr<Product> product;
    int physicalQuantity = 0;
    int reservedQuantity = 0;

    int getAvailableQuantity() const {
        return physicalQuantity - reservedQuantity;
    }
};

class WarehouseStorage {
private:
    std::string name_;
    std::vector<StockRecord> records_;
    std::shared_ptr<ILogger> logger_;

    StockRecord* findRecordMutable(int productId);
    const StockRecord* findRecordConst(int productId) const;

public:
    explicit WarehouseStorage(std::string name, std::shared_ptr<ILogger> logger = nullptr);

    void setLogger(std::shared_ptr<ILogger> logger) { logger_ = std::move(logger); }
    const std::string& getName() const;

    auto begin() const { return records_.begin(); }
    auto end() const { return records_.end(); }

    static std::unique_ptr<Product> createProductByType(
        const std::string& type,
        int id,
        const std::string& name,
        Price price,
        int quantity,
        double weightKg);

    void addProduct(std::unique_ptr<Product> product);
    void updatePrice(int productId, Price newPrice, const std::string& changedBy = "admin");
    void updateStock(int productId, int signedDelta);
    void removeProduct(int productId);

    void transferTo(WarehouseStorage& targetWarehouse, int productId, int quantity);
    void reserveItems(const std::vector<std::pair<int, int>>& items);
    void commitShipment(const std::vector<OrderItem>& items);
    void releaseReservation(const std::vector<OrderItem>& items);

    bool hasProduct(int productId) const;
    const Product& getProduct(int productId) const;
    int getPhysicalQuantity(int productId) const;
    int getReservedQuantity(int productId) const;
    int getAvailableQuantity(int productId) const;

    std::string toString() const;
    friend std::ostream& operator<<(std::ostream& os, const WarehouseStorage& warehouse);
};