#include "WarehouseStorage.h"
#include <algorithm>
#include <cctype>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace {
    std::string toLowerCopy(std::string str) {
        std::transform(str.begin(), str.end(), str.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return str;
    }
}

WarehouseStorage::WarehouseStorage(std::string name, std::shared_ptr<ILogger> logger)
    : name_(std::move(name)),
    logger_(std::move(logger)) {
    if (name_.empty()) {
        throw std::invalid_argument("Warehouse name cannot be empty");
    }
}

const std::string& WarehouseStorage::getName() const {
    return name_;
}

StockRecord* WarehouseStorage::findRecordMutable(int productId) {
    for (auto& rec : records_) {
        if (rec.product->getId() == productId) {
            return &rec;
        }
    }
    return nullptr;
}

const StockRecord* WarehouseStorage::findRecordConst(int productId) const {
    for (const auto& rec : records_) {
        if (rec.product->getId() == productId) {
            return &rec;
        }
    }
    return nullptr;
}

std::unique_ptr<Product> WarehouseStorage::createProductByType(
    const std::string& type,
    int id,
    const std::string& name,
    Price price,
    int quantity,
    double weightKg) {
    if (id <= 0) {
        throw std::invalid_argument("Product ID must be positive");
    }
    if (name.empty()) {
        throw std::invalid_argument("Product name cannot be empty");
    }
    if (quantity < 0) {
        throw std::invalid_argument("Product quantity cannot be negative");
    }
    if (weightKg <= 0.0) {
        throw std::invalid_argument("Product weight must be positive");
    }

    int priceKopecks = static_cast<int>(Lab1Adapter::priceToKopecks(price));
    std::string key = toLowerCopy(type);

    if (key == "smartphone") {
        SmartphoneFactory factory;
        return factory.createProduct(id, name, priceKopecks, quantity, weightKg);
    }
    if (key == "laptop") {
        LaptopFactory factory;
        return factory.createProduct(id, name, priceKopecks, quantity, weightKg);
    }
    if (key == "tshirt" || key == "t-shirt") {
        TShirtFactory factory;
        return factory.createProduct(id, name, priceKopecks, quantity, weightKg);
    }
    if (key == "jacket") {
        JacketFactory factory;
        return factory.createProduct(id, name, priceKopecks, quantity, weightKg);
    }
    if (key == "milk") {
        MilkFactory factory;
        return factory.createProduct(id, name, priceKopecks, quantity, weightKg);
    }
    if (key == "bread") {
        BreadFactory factory;
        return factory.createProduct(id, name, priceKopecks, quantity, weightKg);
    }

    throw std::invalid_argument("Unknown product type '" + type +
        "'. Allowed: Smartphone, Laptop, TShirt, Jacket, Milk, Bread");
}

void WarehouseStorage::addProduct(std::unique_ptr<Product> product) {
    if (!product) {
        throw std::invalid_argument("Cannot add null product to warehouse");
    }
    int id = product->getId();
    if (hasProduct(id)) {
        throw std::runtime_error("Product with ID " + std::to_string(id) +
            " already exists in warehouse '" + name_ + "'");
    }

    int initialQty = Lab1Adapter::getProductQuantity(*product);
    if (initialQty < 0) {
        throw std::invalid_argument("Initial product quantity cannot be negative");
    }

    std::string productInfo = toLogString(*product); // Используем operator<< для Product

    StockRecord rec;
    rec.product = std::move(product);
    rec.physicalQuantity = initialQty;
    rec.reservedQuantity = 0;
    records_.push_back(std::move(rec));

    if (logger_) {
        logger_->log(LogEvent(
            LogLevel::INFO,
            "WAREHOUSE",
            "Warehouse '" + name_ + "': received " + productInfo
        ));
    }
}

void WarehouseStorage::updatePrice(int productId, Price newPrice, const std::string& changedBy) {
    StockRecord* rec = findRecordMutable(productId);
    if (!rec) {
        throw std::runtime_error("Product ID " + std::to_string(productId) +
            " not found in warehouse '" + name_ + "'");
    }
    double oldRubles = Lab1Adapter::priceToRubles(rec->product->getPrice());
    double newRubles = Lab1Adapter::priceToRubles(newPrice);
    Lab1Adapter::tryUpdateProductPrice(*rec->product, newPrice);

    if (logger_) {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2)
            << "Price change in '" << name_ << "': " << *rec->product
            << " | old=" << oldRubles << " -> new=" << newRubles
            << " (user: " << changedBy << ")";
        logger_->log(LogEvent(LogLevel::INFO, "PRICE", oss.str()));
    }
}

void WarehouseStorage::updateStock(int productId, int signedDelta) {
    StockRecord* rec = findRecordMutable(productId);
    if (!rec) {
        throw std::runtime_error("Product ID " + std::to_string(productId) +
            " not found in warehouse '" + name_ + "'");
    }

    int newPhysical = rec->physicalQuantity + signedDelta;
    if (newPhysical < 0) {
        throw std::runtime_error("Cannot reduce physical stock below 0 for product ID " +
            std::to_string(productId));
    }
    if (newPhysical < rec->reservedQuantity) {
        throw std::runtime_error("Cannot reduce physical stock below reserved quantity (" +
            std::to_string(rec->reservedQuantity) + ") for product ID " +
            std::to_string(productId));
    }

    rec->physicalQuantity = newPhysical;
    Lab1Adapter::tryUpdateProductQuantity(*rec->product, newPhysical);

    if (logger_) {
        std::ostringstream oss;
        oss << "Warehouse '" << name_ << "': stock updated by "
            << (signedDelta >= 0 ? "+" : "") << signedDelta
            << " for " << *rec->product
            << " (available=" << rec->getAvailableQuantity() << ")";
        logger_->log(LogEvent(LogLevel::INFO, "WAREHOUSE", oss.str()));
    }
}

void WarehouseStorage::removeProduct(int productId) {
    auto it = std::find_if(records_.begin(), records_.end(),
        [productId](const StockRecord& r) { return r.product->getId() == productId; });
    if (it == records_.end()) {
        throw std::runtime_error("Product ID " + std::to_string(productId) +
            " not found in warehouse '" + name_ + "'");
    }
    if (it->reservedQuantity > 0) {
        throw std::runtime_error("Cannot remove product ID " + std::to_string(productId) +
            ": " + std::to_string(it->reservedQuantity) +
            " units are reserved by active orders");
    }

    std::string removedInfo = toLogString(*it->product);
    records_.erase(it);

    if (logger_) {
        logger_->log(LogEvent(
            LogLevel::INFO,
            "WAREHOUSE",
            "Warehouse '" + name_ + "': removed " + removedInfo
        ));
    }
}

void WarehouseStorage::transferTo(WarehouseStorage& targetWarehouse, int productId, int quantity) {
    if (&targetWarehouse == this) {
        throw std::invalid_argument("Source and target warehouses must be different");
    }
    if (quantity <= 0) {
        throw std::invalid_argument("Transfer quantity must be positive");
    }

    StockRecord* src = findRecordMutable(productId);
    if (!src) {
        throw std::runtime_error("Product ID " + std::to_string(productId) +
            " not found in source warehouse '" + name_ + "'");
    }
    if (src->getAvailableQuantity() < quantity) {
        throw std::runtime_error("Insufficient available (unreserved) stock in '" + name_ +
            "' for transfer. Available: " + std::to_string(src->getAvailableQuantity()));
    }

    std::string productName = src->product->getName();

    StockRecord* dst = targetWarehouse.findRecordMutable(productId);
    if (dst) {
        dst->physicalQuantity += quantity;
        Lab1Adapter::tryUpdateProductQuantity(*dst->product, dst->physicalQuantity);
    }
    else {
        std::unique_ptr<Product> cloned = src->product->clone();
        Lab1Adapter::tryUpdateProductQuantity(*cloned, quantity);
        StockRecord newRec;
        newRec.product = std::move(cloned);
        newRec.physicalQuantity = quantity;
        newRec.reservedQuantity = 0;
        targetWarehouse.records_.push_back(std::move(newRec));
    }

    src->physicalQuantity -= quantity;
    Lab1Adapter::tryUpdateProductQuantity(*src->product, src->physicalQuantity);

    if (logger_) {
        logger_->log(LogEvent(
            LogLevel::INFO,
            "WAREHOUSE",
            "Transfer: moved " + std::to_string(quantity) + " units of '" + productName +
            "' (ID " + std::to_string(productId) + ") from '" + name_ +
            "' to '" + targetWarehouse.getName() + "'"
        ));
    }
}

void WarehouseStorage::reserveItems(const std::vector<std::pair<int, int>>& items) {
    if (items.empty()) {
        throw std::invalid_argument("Order must contain at least one item");
    }

    std::unordered_map<int, int> requiredByProduct;
    for (const auto& entry : items) {
        int productId = entry.first;
        int qty = entry.second;
        if (qty <= 0) {
            throw std::invalid_argument("Requested quantity must be positive for product ID " +
                std::to_string(productId));
        }
        requiredByProduct[productId] += qty;
    }

    for (const auto& kv : requiredByProduct) {
        const StockRecord* rec = findRecordConst(kv.first);
        if (!rec) {
            throw std::runtime_error("Product ID " + std::to_string(kv.first) +
                " does not exist in warehouse '" + name_ + "'");
        }
        if (rec->getAvailableQuantity() < kv.second) {
            throw std::runtime_error("Insufficient available stock for '" + rec->product->getName() +
                "' (ID " + std::to_string(kv.first) + "): requested " +
                std::to_string(kv.second) + ", available " +
                std::to_string(rec->getAvailableQuantity()));
        }
    }

    std::ostringstream reservedSummary;
    reservedSummary << "Warehouse '" << name_ << "': reserved ";
    bool first = true;
    for (const auto& kv : requiredByProduct) {
        StockRecord* rec = findRecordMutable(kv.first);
        rec->reservedQuantity += kv.second;
        if (!first) reservedSummary << ", ";
        first = false;
        reservedSummary << "'" << rec->product->getName() << "' (ID " << kv.first << ") x" << kv.second;
    }

    if (logger_) {
        logger_->log(LogEvent(LogLevel::INFO, "WAREHOUSE", reservedSummary.str()));
    }
}

void WarehouseStorage::commitShipment(const std::vector<OrderItem>& items) {
    for (const auto& item : items) {
        int productId = std::stoi(item.getProductId());
        int qty = Lab1Adapter::quantityToInt(item.getQuantity());
        StockRecord* rec = findRecordMutable(productId);
        if (!rec) {
            throw std::runtime_error("Product ID " + std::to_string(productId) + " missing during shipment");
        }
        if (rec->reservedQuantity < qty || rec->physicalQuantity < qty) {
            throw std::runtime_error("Inconsistent stock state during shipment for product ID " +
                std::to_string(productId));
        }
        rec->reservedQuantity -= qty;
        rec->physicalQuantity -= qty;
        Lab1Adapter::tryUpdateProductQuantity(*rec->product, rec->physicalQuantity);
    }

    if (logger_) {
        logger_->log(LogEvent(
            LogLevel::INFO,
            "WAREHOUSE",
            "Warehouse '" + name_ + "': shipped order items and deducted physical stock | " + toLogString(*this)
        ));
    }
}

void WarehouseStorage::releaseReservation(const std::vector<OrderItem>& items) {
    for (const auto& item : items) {
        int productId = std::stoi(item.getProductId());
        int qty = Lab1Adapter::quantityToInt(item.getQuantity());
        StockRecord* rec = findRecordMutable(productId);
        if (rec) {
            rec->reservedQuantity = std::max(0, rec->reservedQuantity - qty);
        }
    }

    if (logger_) {
        logger_->log(LogEvent(
            LogLevel::INFO,
            "WAREHOUSE",
            "Warehouse '" + name_ + "': released reserved stock after cancellation"
        ));
    }
}

bool WarehouseStorage::hasProduct(int productId) const {
    return findRecordConst(productId) != nullptr;
}

const Product& WarehouseStorage::getProduct(int productId) const {
    const StockRecord* rec = findRecordConst(productId);
    if (!rec) {
        throw std::runtime_error("Product ID " + std::to_string(productId) +
            " not found in warehouse '" + name_ + "'");
    }
    return *rec->product;
}

int WarehouseStorage::getPhysicalQuantity(int productId) const {
    const StockRecord* rec = findRecordConst(productId);
    if (!rec) {
        throw std::runtime_error("Product ID " + std::to_string(productId) + " not found");
    }
    return rec->physicalQuantity;
}

int WarehouseStorage::getReservedQuantity(int productId) const {
    const StockRecord* rec = findRecordConst(productId);
    if (!rec) {
        throw std::runtime_error("Product ID " + std::to_string(productId) + " not found");
    }
    return rec->reservedQuantity;
}

int WarehouseStorage::getAvailableQuantity(int productId) const {
    const StockRecord* rec = findRecordConst(productId);
    if (!rec) {
        throw std::runtime_error("Product ID " + std::to_string(productId) + " not found");
    }
    return rec->getAvailableQuantity();
}

std::string WarehouseStorage::toString() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    oss << "=== Warehouse [" << name_ << "] ===\n";
    if (records_.empty()) {
        oss << "  (empty)\n";
        return oss.str();
    }
    for (const auto& rec : *this) {
        oss << "  ID " << rec.product->getId()
            << " | " << rec.product->getName()
            << " (" << Lab1Adapter::getProductCategory(*rec.product) << ")"
            << " | Price: " << Lab1Adapter::priceToRubles(rec.product->getPrice()) << " rub"
            << " | Weight: " << Lab1Adapter::weightToKg(rec.product->getWeight()) << " kg"
            << " | Physical: " << rec.physicalQuantity
            << " | Reserved: " << rec.reservedQuantity
            << " | Available: " << rec.getAvailableQuantity() << "\n";
    }
    return oss.str();
}

std::ostream& operator<<(std::ostream& os, const WarehouseStorage& warehouse) {
    os << "WarehouseStorage[" << warehouse.name_ << ": ";
    if (warehouse.records_.empty()) {
        os << "empty";
    }
    else {
        for (std::size_t i = 0; i < warehouse.records_.size(); ++i) {
            if (i > 0) os << ", ";
            const auto& rec = warehouse.records_[i];
            os << rec.product->getName() << "(ID=" << rec.product->getId()
                << ", phys=" << rec.physicalQuantity
                << ", res=" << rec.reservedQuantity
                << ", avail=" << rec.getAvailableQuantity() << ")";
        }
    }
    os << "]";
    return os;
}