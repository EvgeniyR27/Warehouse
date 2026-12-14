#include "ShopFacade.h"

#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <utility>

ShopFacade::ShopFacade()
    : logger_(std::make_shared<LoggingProxy>()),
    mediator_(logger_) {
}

void ShopFacade::logUserCommand(const std::string& text) const {
    if (!logger_) return;
    LogEvent ev;
    ev.timestamp = LogEvent::getCurrentTimestamp();
    ev.level = LogLevel::INFO;
    ev.source = "USER";
    ev.message = text;
    logger_->log(ev);
}

void ShopFacade::logError(const std::string& text) const {
    if (!logger_) return;
    LogEvent ev;
    ev.timestamp = LogEvent::getCurrentTimestamp();
    ev.level = LogLevel::ERROR;
    ev.source = "ERROR";
    ev.message = text;
    logger_->log(ev);
}

std::shared_ptr<LoggingProxy> ShopFacade::getLogger() const noexcept {
    return logger_;
}

ShopMediator& ShopFacade::getMediator() noexcept {
    return mediator_;
}

const ShopMediator& ShopFacade::getMediator() const noexcept {
    return mediator_;
}

void ShopFacade::setLogger(const std::string& type, const std::string& filename) {
    try {
        logger_->setLoggerFromString(type, filename);
        logUserCommand("Command: set_logger " + type + (type == "file" ? " " + filename : ""));
        std::cout << "[OK] Логгер переключен на: " << type
            << (type == "file" ? " (" + filename + ")" : "") << "\n";
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

void ShopFacade::setFormat(const std::string& format) {
    try {
        logger_->setFormatterFromString(format);
        logUserCommand("Command: set_format " + format);
        std::cout << "[OK] Формат логов переключен на: " << format << "\n";
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

int ShopFacade::addProduct(const std::string& category,
    const std::string& name,
    double price,
    int quantity,
    double weight,
    const std::string& warehouse,
    const std::string& manufacturer,
    const std::string& baseCharacteristics) {
    logUserCommand("Command: add product " + category + " \"" + name + "\"");
    try {
        auto& storage = mediator_.getWarehouse(warehouse);
        if (storage.getTotalPhysicalQuantity() + quantity > settings_.warehouseLoadLimit) {
            throw std::runtime_error("Warehouse '" + warehouse + "' load limit exceeded (" +
                std::to_string(settings_.warehouseLoadLimit) + ")");
        }
        int id = storage.addProduct(category, name, price, quantity, weight, manufacturer, baseCharacteristics);
        std::cout << "[OK] Товар '" << name << "' добавлен на склад " << warehouse
            << " (ID #" << id << ", кол-во: " << quantity << ")\n";
        return id;
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

void ShopFacade::updateProductPrice(int productId, double newPrice, const std::string& warehouse) {
    logUserCommand("Command: change price #" + std::to_string(productId) + " -> " + std::to_string(newPrice));
    try {
        mediator_.getWarehouse(warehouse).updatePrice(productId, newPrice, "admin");
        std::cout << "[OK] Цена товара #" << productId << " обновлена: "
            << std::fixed << std::setprecision(2) << newPrice << " руб.\n";
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

void ShopFacade::updateProductStock(int productId, int delta, const std::string& warehouse) {
    logUserCommand("Command: update stock #" + std::to_string(productId) + " delta=" + std::to_string(delta));
    try {
        auto& storage = mediator_.getWarehouse(warehouse);
        if (delta > 0 && storage.getTotalPhysicalQuantity() + delta > settings_.warehouseLoadLimit) {
            throw std::runtime_error("Warehouse '" + warehouse + "' load limit exceeded");
        }
        storage.updateStock(productId, delta);
        std::cout << "[OK] Остаток товара #" << productId << " обновлён\n";
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

void ShopFacade::removeProduct(int productId, const std::string& warehouse) {
    logUserCommand("Command: remove product #" + std::to_string(productId));
    try {
        mediator_.getWarehouse(warehouse).removeProduct(productId);
        std::cout << "[OK] Товар #" << productId << " удалён со склада " << warehouse << "\n";
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

void ShopFacade::transferProduct(int productId, int quantity, const std::string& fromWarehouse, const std::string& toWarehouse) {
    logUserCommand("Command: transfer #" + std::to_string(productId) + " qty=" + std::to_string(quantity));
    try {
        if (fromWarehouse == toWarehouse) {
            throw std::runtime_error("Source and target warehouses must differ");
        }
        auto& from = mediator_.getWarehouse(fromWarehouse);
        auto& to = mediator_.getWarehouse(toWarehouse);
        if (to.getTotalPhysicalQuantity() + quantity > settings_.warehouseLoadLimit) {
            throw std::runtime_error("Target warehouse '" + toWarehouse + "' load limit exceeded");
        }
        from.transferTo(to, productId, quantity);
        std::cout << "[OK] Перемещено " << quantity << " шт. товара #" << productId
            << " (" << fromWarehouse << " -> " << toWarehouse << ")\n";
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

int ShopFacade::createOrder(const std::string& customer,
    const std::vector<std::pair<int, int>>& items,
    const std::string& deliveryType,
    const std::string& region,
    const std::string& discountType,
    const std::string& warehouse) {
    logUserCommand("Command: create order for '" + customer + "'");
    try {
        std::string actualDelivery = deliveryType.empty() ? settings_.defaultDeliveryType : deliveryType;
        std::string actualRegion = region.empty() ? settings_.region : region;

        auto order = mediator_.createOrderWithGlobalDiscounts(
            customer, items, actualDelivery, actualRegion,
            discountType, warehouse, activeDiscounts_);

        std::cout << "[OK] Заказ #" << order->getId() << " оформлен для клиента '" << customer << "'\n";
        return order->getId();
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

void ShopFacade::confirmPayment(int orderId) {
    logUserCommand("Command: confirm payment #" + std::to_string(orderId));
    try {
        mediator_.confirmPayment(orderId);
        std::cout << "[OK] Оплата заказа #" << orderId << " подтверждена\n";
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

void ShopFacade::shipOrder(int orderId) {
    logUserCommand("Command: ship order #" + std::to_string(orderId));
    try {
        mediator_.shipOrder(orderId);
        std::cout << "[OK] Заказ #" << orderId << " отгружен\n";
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

void ShopFacade::deliverOrder(int orderId) {
    logUserCommand("Command: deliver order #" + std::to_string(orderId));
    try {
        mediator_.deliverOrder(orderId);
        std::cout << "[OK] Заказ #" << orderId << " доставлен\n";
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

void ShopFacade::cancelOrder(int orderId) {
    logUserCommand("Command: cancel order #" + std::to_string(orderId));
    try {
        mediator_.cancelOrder(orderId);
        std::cout << "[OK] Заказ #" << orderId << " отменён\n";
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

void ShopFacade::activateDiscount(const std::string& type, double value, const std::string& validUntil) {
    logUserCommand("Command: activate discount " + type);
    DiscountData disc;
    disc.type = type;
    disc.isActive = true;
    disc.validUntil = validUntil;

    if (type == "cashback" || type == "cashback5") {
        disc.cashbackRate = (value > 0.0) ? value : 5.0;
    }
    else if (type == "percent" || type == "percent10") {
        disc.percent = (value > 0.0) ? value : 10.0;
    }

    bool updated = false;
    for (auto& existing : activeDiscounts_) {
        if (existing.type == type) {
            existing = disc;
            updated = true;
            break;
        }
    }
    if (!updated) {
        activeDiscounts_.push_back(std::move(disc));
    }

    std::cout << "[OK] Акция '" << type << "' активирована\n";
}

void ShopFacade::showProducts(const std::string& warehouse) const {
    logUserCommand("Command: show products" + (warehouse.empty() ? "" : " " + warehouse));
    if (warehouse.empty()) {
        std::cout << mediator_.getWarehouse("Main") << mediator_.getWarehouse("Reserve");
    }
    else {
        std::cout << mediator_.getWarehouse(warehouse);
    }
}

void ShopFacade::showOrders() const {
    logUserCommand("Command: show orders");
    const auto& orders = mediator_.getOrderManager().getAllOrders();
    std::cout << "=== Список заказов (всего: " << orders.size() << ") ===\n";
    if (orders.empty()) {
        std::cout << "  (заказов нет)\n";
        return;
    }
    for (const auto& order : orders) {
        std::cout << "  " << *order << "\n";
    }
}

void ShopFacade::showStatus() const {
    logUserCommand("Command: status");
    const auto& om = mediator_.getOrderManager();
    std::cout << "=== Сводка магазина ===\n"
        << "  Всего заказов: " << om.getAllOrders().size()
        << " | Активных: " << om.countTotalActiveOrders()
        << " | Оплаченная выручка: " << std::fixed << std::setprecision(2)
        << om.calculatePaidRevenue() << " руб.\n";
}

void ShopFacade::showStatistics() const {
    showStatus();
    std::cout << "  Настройки: maxActiveOrders=" << settings_.maxActiveOrders
        << ", warehouseLoadLimit=" << settings_.warehouseLoadLimit
        << ", defaultDelivery=" << settings_.defaultDeliveryType
        << ", region=" << settings_.region
        << ", VAT=" << static_cast<int>(settings_.vatRate * 100.0) << "%\n";
    std::cout << "  Активные акции (" << activeDiscounts_.size() << "): ";
    if (activeDiscounts_.empty()) {
        std::cout << "нет\n";
    }
    else {
        for (size_t i = 0; i < activeDiscounts_.size(); ++i) {
            const auto& d = activeDiscounts_[i];
            std::cout << d.type << " (";
            if (d.percent > 0.0) {
                std::cout << static_cast<int>(d.percent) << "%";
            }
            else if (d.cashbackRate > 0.0) {
                std::cout << "cashback " << static_cast<int>(d.cashbackRate) << "%";
            }
            else {
                std::cout << "active";
            }
            std::cout << ", до " << d.validUntil << ")"
                << (i + 1 < activeDiscounts_.size() ? ", " : "\n");
        }
    }
}

ShopMemento ShopFacade::createMemento() const {
    std::vector<ProductData> productsData;
    std::vector<WarehouseStockData> stockData;

    mediator_.exportWarehousesState(productsData, stockData);
    std::vector<OrderData> ordersData = mediator_.exportOrdersState();

    ShopMemento memento(std::move(productsData),
        std::move(stockData),
        std::move(ordersData),
        activeDiscounts_,
        settings_,
        FileValidator::kExpectedVersion,
        "");
    memento.setChecksum(FileValidator::computeCRC32(ShopSaver::serializeToJson(memento)));
    return memento;
}

void ShopFacade::restore(const ShopMemento& memento) {
    settings_ = memento.getShopSettings();
    activeDiscounts_ = memento.getActiveDiscounts();
    mediator_.restoreFullState(memento);
    notifyObservers();
}

void ShopFacade::notifyObservers() {
    mediator_.rebindAndNotifyObservers();
}

void ShopFacade::saveShop(const std::string& filename) {
    logUserCommand("Command: save " + filename);
    try {
        ShopSaver saver;
        saver.save(*this, filename);

        if (logger_) {
            LogEvent ev;
            ev.timestamp = LogEvent::getCurrentTimestamp();
            ev.level = LogLevel::INFO;
            ev.source = "SAVE";
            ev.message = "Shop state successfully saved to '" + filename + "'";
            logger_->log(ev);
        }
        std::cout << "[OK] Состояние магазина сохранено в файл: " << filename << "\n";
    }
    catch (const std::exception& ex) {
        logError(std::string("Save failed: ") + ex.what());
        throw;
    }
}

void ShopFacade::loadShop(const std::string& filename) {
    logUserCommand("Command: load " + filename);
    try {
        ShopLoader loader;
        ShopMemento loadedMemento = loader.load(filename);
        restore(loadedMemento);

        if (logger_) {
            LogEvent ev;
            ev.timestamp = LogEvent::getCurrentTimestamp();
            ev.level = LogLevel::INFO;
            ev.source = "LOAD";
            ev.message = "Shop state restored from '" + filename + "' (CRC32: " + loadedMemento.getChecksum() + ")";
            logger_->log(ev);
        }
        std::cout << "[OK] Состояние магазина восстановлено из файла: " << filename << "\n";
    }
    catch (const std::exception& ex) {
        logError(std::string("Load failed: ") + ex.what());
        throw;
    }
}