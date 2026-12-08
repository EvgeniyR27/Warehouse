#pragma once
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include "Lab1Adapter.h"
#include "ProductFactory.h"
#include "OrderItem.h"

struct StockRecord {
    std::unique_ptr<Product> product;
    int physicalQuantity = 0; // Физический остаток на полке
    int reservedQuantity = 0; // Зарезервировано под активные заказы

    int getAvailableQuantity() const {
        return physicalQuantity - reservedQuantity;
    }
};

class WarehouseStorage {
private:
    std::string name_;
    std::vector<StockRecord> records_;

    StockRecord* findRecordMutable(int productId);
    const StockRecord* findRecordConst(int productId) const;

public:
    explicit WarehouseStorage(std::string name);

    const std::string& getName() const;

    // Поддержка range-for и стандартных итераторов (как в ЛР №1)
    auto begin() const { return records_.begin(); }
    auto end() const { return records_.end(); }

    // Создаёт товар через фабрики из 1-й работы
    static std::unique_ptr<Product> createProductByType(
        const std::string& type,
        int id,
        const std::string& name,
        Price price,
        int quantity,
        double weightKg);

    void addProduct(std::unique_ptr<Product> product);
    void updatePrice(int productId, Price newPrice);
    void updateStock(int productId, int signedDelta);
    void removeProduct(int productId);

    // Перемещение свободного остатка на другой склад с клонированием через Product::clone()
    void transferTo(WarehouseStorage& targetWarehouse, int productId, int quantity);

    // Атомарное резервирование списка позиций для заказа (либо все, либо ни одной)
    void reserveItems(const std::vector<std::pair<int, int>>& items);

    // Списание физического остатка при отправке заказа
    void commitShipment(const std::vector<OrderItem>& items);

    // Освобождение резерва при отмене заказа до отправки
    void releaseReservation(const std::vector<OrderItem>& items);

    bool hasProduct(int productId) const;
    const Product& getProduct(int productId) const;
    int getPhysicalQuantity(int productId) const;
    int getReservedQuantity(int productId) const;
    int getAvailableQuantity(int productId) const;

    std::string toString() const;
};