#include "WarehouseStorage.h"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>

int WarehouseStorage::nextProductId_ = 1;

namespace {
    std::string toLowerCopy(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return s;
    }
} // namespace

std::shared_ptr<Product> WarehouseStorage::makeConcreteProduct(const std::string& category,
    int id,
    const std::string& name,
    double price,
    int quantity,
    double weight) {
    Price p = Lab1Adapter::makePriceFromRubles(price);
    Quantity q(quantity);
    Weight w = Lab1Adapter::makeWeightFromKg(weight);

    std::string key = toLowerCopy(category);
    if (key == "laptop") {
        return std::make_shared<Laptop>(id, name, p, q, w);
    }
    if (key == "tshirt" || key == "t-shirt") {
        return std::make_shared<TShirt>(id, name, p, q, w);
    }
    if (key == "jacket") {
        return std::make_shared<Jacket>(id, name, p, q, w);
    }
    if (key == "milk") {
        return std::make_shared<Milk>(id, name, p, q, w);
    }
    if (key == "bread") {
        return std::make_shared<Bread>(id, name, p, q, w);
    }
    return std::make_shared<Smartphone>(id, name, p, q, w);
}

WarehouseStorage::WarehouseStorage(std::string warehouseName, std::shared_ptr<ILogger> logger)
    : warehouseName_(std::move(warehouseName)),
    logger_(std::move(logger)),
    lab1Warehouse_(1000) {
}

void WarehouseStorage::setLogger(std::shared_ptr<ILogger> logger) {
    logger_ = std::move(logger);
}

const std::string& WarehouseStorage::getName() const noexcept {
    return warehouseName_;
}

void WarehouseStorage::writeLog(LogLevel level, const std::string& source, const std::string& message) const {
    if (!logger_) {
        return;
    }
    LogEvent ev;
    ev.timestamp = LogEvent::getCurrentTimestamp();
    ev.level = level;
    ev.source = source;
    ev.message = message;
    logger_->log(ev);
}

void WarehouseStorage::syncLab1Warehouse() {
    lab1Warehouse_ = Warehouse(1000);
    for (const auto& entry : items_) {
        if (entry.second.product) {
            lab1Warehouse_.addProduct(entry.second.product->clone());
        }
    }
}

int WarehouseStorage::addProduct(const std::string& category,
    const std::string& name,
    double price,
    int quantity,
    double weight,
    const std::string& manufacturer,
    const std::string& baseCharacteristics) {
    if (price < 0.0 || quantity < 0 || weight < 0.0) {
        throw std::runtime_error("Invalid product parameters (negative price, quantity, or weight)");
    }

    int id = nextProductId_++;
    auto prod = makeConcreteProduct(category, id, name, price, quantity, weight);

    StoredProductRecord record{
        prod,
        category,
        manufacturer,
        baseCharacteristics,
        0
    };
    items_.emplace(id, std::move(record));
    syncLab1Warehouse();

    std::ostringstream msg;
    msg << "[" << warehouseName_ << "] Added product (" << category << "): " << *prod;
    writeLog(LogLevel::INFO, "WAREHOUSE", msg.str());

    return id;
}

void WarehouseStorage::updatePrice(int productId, double newPrice, const std::string& actor) {
    auto it = items_.find(productId);
    if (it == items_.end()) {
        throw std::runtime_error("Product #" + std::to_string(productId) + " not found in " + warehouseName_);
    }
    if (newPrice < 0.0) {
        throw std::runtime_error("Price cannot be negative");
    }

    double oldPrice = Lab1Adapter::priceToRubles(it->second.product->getPrice());
    it->second.product->setPrice(Lab1Adapter::makePriceFromRubles(newPrice));
    syncLab1Warehouse();

    std::ostringstream msg;
    msg << std::fixed << std::setprecision(2)
        << "[" << warehouseName_ << "] Price changed for '" << it->second.product->getName()
        << "' (ID #" << productId << "): old=" << oldPrice << " -> new=" << newPrice
        << " (by " << actor << ")";
    writeLog(LogLevel::INFO, "PRICE", msg.str());
}

void WarehouseStorage::updateStock(int productId, int delta) {
    auto it = items_.find(productId);
    if (it == items_.end()) {
        throw std::runtime_error("Product #" + std::to_string(productId) + " not found in " + warehouseName_);
    }

    int currentQty = Lab1Adapter::quantityToInt(it->second.product->getQuantity());
    int updatedQty = currentQty + delta;
    if (updatedQty < it->second.reservedQuantity) {
        throw std::runtime_error("Cannot reduce stock below reserved quantity for product #" + std::to_string(productId));
    }

    it->second.product->changeQuantity(delta);
    syncLab1Warehouse();

    std::ostringstream msg;
    msg << "[" << warehouseName_ << "] Stock updated for ID #" << productId
        << " (" << currentQty << " -> " << updatedQty << ")";
    writeLog(LogLevel::INFO, "WAREHOUSE", msg.str());
}

void WarehouseStorage::removeProduct(int productId) {
    auto it = items_.find(productId);
    if (it == items_.end()) {
        throw std::runtime_error("Product #" + std::to_string(productId) + " not found in " + warehouseName_);
    }
    if (it->second.reservedQuantity > 0) {
        throw std::runtime_error("Cannot remove product #" + std::to_string(productId) + " with active reservations");
    }

    std::string removedName = it->second.product->getName();
    items_.erase(it);
    syncLab1Warehouse();

    writeLog(LogLevel::INFO, "WAREHOUSE",
        "[" + warehouseName_ + "] Removed product #" + std::to_string(productId) + " ('" + removedName + "')");
}

void WarehouseStorage::reserveItems(const std::vector<std::pair<int, int>>& items) {
    for (const auto& entry : items) {
        int productId = entry.first;
        int qty = entry.second;
        if (qty <= 0) {
            throw std::runtime_error("Reserved quantity must be positive");
        }
        auto it = items_.find(productId);
        if (it == items_.end()) {
            throw std::runtime_error("Product #" + std::to_string(productId) + " not found in " + warehouseName_);
        }
        int available = Lab1Adapter::quantityToInt(it->second.product->getQuantity()) - it->second.reservedQuantity;
        if (available < qty) {
            throw std::runtime_error("Insufficient available stock for product #" + std::to_string(productId));
        }
    }

    for (const auto& entry : items) {
        items_.at(entry.first).reservedQuantity += entry.second;
    }

    writeLog(LogLevel::INFO, "WAREHOUSE",
        "[" + warehouseName_ + "] Reserved " + std::to_string(items.size()) + " line item(s) for order");
}

void WarehouseStorage::releaseReservation(const std::vector<std::pair<int, int>>& items) {
    for (const auto& entry : items) {
        auto it = items_.find(entry.first);
        if (it != items_.end()) {
            it->second.reservedQuantity = std::max(0, it->second.reservedQuantity - entry.second);
        }
    }

    writeLog(LogLevel::INFO, "WAREHOUSE",
        "[" + warehouseName_ + "] Released reservation for " + std::to_string(items.size()) + " line item(s)");
}

void WarehouseStorage::releaseReservation(const std::vector<OrderItem>& items) {
    std::vector<std::pair<int, int>> pairs;
    pairs.reserve(items.size());
    for (const auto& item : items) {
        pairs.emplace_back(std::stoi(item.getProductId()), Lab1Adapter::quantityToInt(item.getQuantity()));
    }
    releaseReservation(pairs);
}

void WarehouseStorage::commitShipment(const std::vector<std::pair<int, int>>& items) {
    for (const auto& entry : items) {
        int productId = entry.first;
        int qty = entry.second;
        auto it = items_.find(productId);
        if (it == items_.end()) {
            throw std::runtime_error("Product #" + std::to_string(productId) + " missing during shipment");
        }
        int physical = Lab1Adapter::quantityToInt(it->second.product->getQuantity());
        if (physical < qty || it->second.reservedQuantity < qty) {
            throw std::runtime_error("Inconsistent stock/reservation for product #" + std::to_string(productId));
        }
        it->second.reservedQuantity -= qty;
        it->second.product->changeQuantity(-qty);
    }
    syncLab1Warehouse();

    writeLog(LogLevel::INFO, "WAREHOUSE",
        "[" + warehouseName_ + "] Committed shipment and deducted stock for " + std::to_string(items.size()) + " line item(s)");
}

void WarehouseStorage::commitShipment(const std::vector<OrderItem>& items) {
    std::vector<std::pair<int, int>> pairs;
    pairs.reserve(items.size());
    for (const auto& item : items) {
        pairs.emplace_back(std::stoi(item.getProductId()), Lab1Adapter::quantityToInt(item.getQuantity()));
    }
    commitShipment(pairs);
}

void WarehouseStorage::transferTo(WarehouseStorage& target, int productId, int quantity) {
    if (quantity <= 0) {
        throw std::runtime_error("Transfer quantity must be positive");
    }
    auto it = items_.find(productId);
    if (it == items_.end()) {
        throw std::runtime_error("Product #" + std::to_string(productId) + " not found in " + warehouseName_);
    }

    int available = Lab1Adapter::quantityToInt(it->second.product->getQuantity()) - it->second.reservedQuantity;
    if (available < quantity) {
        throw std::runtime_error("Insufficient available stock to transfer product #" + std::to_string(productId));
    }

    it->second.product->changeQuantity(-quantity);
    syncLab1Warehouse();

    auto targetIt = target.items_.find(productId);
    if (targetIt != target.items_.end()) {
        targetIt->second.product->changeQuantity(quantity);
    }
    else {
        auto copyProd = makeConcreteProduct(
            it->second.category,
            productId,
            it->second.product->getName(),
            Lab1Adapter::priceToRubles(it->second.product->getPrice()),
            quantity,
            Lab1Adapter::weightToKg(it->second.product->getWeight()));

        StoredProductRecord copyRec{
            std::move(copyProd),
            it->second.category,
            it->second.manufacturer,
            it->second.baseCharacteristics,
            0
        };
        target.items_.emplace(productId, std::move(copyRec));
    }
    target.syncLab1Warehouse();

    writeLog(LogLevel::INFO, "WAREHOUSE",
        "Transferred " + std::to_string(quantity) + " pcs of product #" + std::to_string(productId) +
        " from " + warehouseName_ + " to " + target.warehouseName_);
}

bool WarehouseStorage::hasProduct(int productId) const {
    return items_.find(productId) != items_.end();
}

const Product& WarehouseStorage::getProduct(int productId) const {
    return *getRecord(productId).product;
}

const StoredProductRecord& WarehouseStorage::getRecord(int productId) const {
    auto it = items_.find(productId);
    if (it == items_.end()) {
        throw std::runtime_error("Product #" + std::to_string(productId) + " not found in " + warehouseName_);
    }
    return it->second;
}

int WarehouseStorage::getAvailableQuantity(int productId) const {
    const auto& rec = getRecord(productId);
    return Lab1Adapter::quantityToInt(rec.product->getQuantity()) - rec.reservedQuantity;
}

int WarehouseStorage::getTotalPhysicalQuantity() const {
    int total = 0;
    for (const auto& entry : items_) {
        total += Lab1Adapter::quantityToInt(entry.second.product->getQuantity());
    }
    return total;
}

double WarehouseStorage::calculateItemsWeight(const std::vector<std::pair<int, int>>& items) const {
    double totalWeight = 0.0;
    for (const auto& entry : items) {
        const auto& rec = getRecord(entry.first);
        totalWeight += Lab1Adapter::weightToKg(rec.product->getWeight()) * entry.second;
    }
    return totalWeight;
}

void WarehouseStorage::exportState(std::vector<ProductData>& outProducts,
    std::vector<WarehouseStockData>& outStock) const {
    for (const auto& entry : items_) {
        int id = entry.first;
        const auto& rec = entry.second;

        bool alreadyExported = false;
        for (const auto& existing : outProducts) {
            if (existing.id == id) {
                alreadyExported = true;
                break;
            }
        }
        if (!alreadyExported) {
            ProductData pd;
            pd.id = id;
            pd.name = rec.product->getName();
            pd.category = rec.category;
            pd.price = Lab1Adapter::priceToRubles(rec.product->getPrice());
            pd.weight = Lab1Adapter::weightToKg(rec.product->getWeight());
            pd.manufacturer = rec.manufacturer;
            pd.baseCharacteristics = rec.baseCharacteristics;
            outProducts.push_back(std::move(pd));
        }

        WarehouseStockData sd;
        sd.warehouseId = warehouseName_;
        sd.productId = id;
        sd.quantity = Lab1Adapter::quantityToInt(rec.product->getQuantity());
        sd.reservedQuantity = rec.reservedQuantity;
        outStock.push_back(std::move(sd));
    }
}

void WarehouseStorage::clearAll() {
    items_.clear();
    lab1Warehouse_ = Warehouse(1000);
}

void WarehouseStorage::restoreProductAndStock(const ProductData& pData, int quantity, int reservedQuantity) {
    auto prod = makeConcreteProduct(pData.category, pData.id, pData.name, pData.price, quantity, pData.weight);
    StoredProductRecord rec{
        std::move(prod),
        pData.category,
        pData.manufacturer,
        pData.baseCharacteristics,
        reservedQuantity
    };
    items_[pData.id] = std::move(rec);
    if (pData.id >= nextProductId_) {
        nextProductId_ = pData.id + 1;
    }
    syncLab1Warehouse();
}

std::ostream& operator<<(std::ostream& os, const WarehouseStorage& storage) {
    os << "=== Склад [" << storage.warehouseName_ << "] (позиций: " << storage.items_.size() << ") ===\n";
    if (storage.items_.empty()) {
        os << "  (пусто)\n";
        return os;
    }
    for (const auto& entry : storage.items_) {
        int id = entry.first;
        const auto& rec = entry.second;
        int phys = Lab1Adapter::quantityToInt(rec.product->getQuantity());
        int avail = phys - rec.reservedQuantity;
        os << "  ID #" << id << " | " << rec.product->getName()
            << " [" << rec.category << "] | Цена: " << std::fixed << std::setprecision(2)
            << Lab1Adapter::priceToRubles(rec.product->getPrice()) << " руб. | Физически: " << phys
            << ", В резерве: " << rec.reservedQuantity << ", Доступно: " << avail << "\n";
    }
    return os;
}