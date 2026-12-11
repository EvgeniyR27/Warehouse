#include "ShopFacade.h"
#include <iomanip>
#include <sstream>

ShopFacade::ShopFacade()
    : logger_(std::make_shared<LoggingProxy>()),
    mediator_(logger_) {
}

void ShopFacade::logUserAction(const std::string& action) const {
    if (logger_) {
        logger_->log(LogEvent(LogLevel::INFO, "USER", action));
    }
}

void ShopFacade::logError(const std::string& errorMsg) const {
    if (logger_) {
        logger_->log(LogEvent(LogLevel::ERROR, "ERROR", errorMsg));
    }
}

std::string ShopFacade::setLogger(const std::string& loggerType, const std::string& filename) {
    try {
        logger_->setLoggerFromString(loggerType, filename);
        return "[OK] Active logger switched to: " + logger_->getCurrentLoggerName();
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

std::string ShopFacade::setFormat(const std::string& formatType) {
    try {
        logger_->setFormatterFromString(formatType);
        return "[OK] Active log format switched to: " + logger_->getCurrentFormatName();
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

std::string ShopFacade::addProduct(const std::string& type,
    int id,
    const std::string& name,
    double priceRubles,
    int quantity,
    double weightKg,
    const std::string& warehouseName) {
    std::ostringstream action;
    action << std::fixed << std::setprecision(2)
        << "add product " << type << " '" << name << "' price=" << priceRubles
        << " qty=" << quantity << " warehouse=" << warehouseName;
    logUserAction(action.str());

    try {
        Price price = Lab1Adapter::makePriceFromRubles(priceRubles);
        auto product = WarehouseStorage::createProductByType(type, id, name, price, quantity, weightKg);
        mediator_.getWarehouse(warehouseName).addProduct(std::move(product));

        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2);
        oss << "[OK] Added product ID " << id << " ('" << name << "', " << type
            << ") to '" << warehouseName << "' | Price: " << priceRubles
            << " rub | Qty: " << quantity << " | Weight: " << weightKg << " kg";
        return oss.str();
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

std::string ShopFacade::updateProductPrice(int productId,
    double newPriceRubles,
    const std::string& warehouseName) {
    std::ostringstream action;
    action << std::fixed << std::setprecision(2)
        << "change price productId=" << productId << " to " << newPriceRubles
        << " (warehouse=" << warehouseName << ")";
    logUserAction(action.str());

    try {
        Price newPrice = Lab1Adapter::makePriceFromRubles(newPriceRubles);
        mediator_.getWarehouse(warehouseName).updatePrice(productId, newPrice, "admin");

        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2);
        oss << "[OK] Updated price for product ID " << productId
            << " in '" << warehouseName << "' to " << newPriceRubles << " rub";
        return oss.str();
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

std::string ShopFacade::updateProductStock(int productId,
    int signedDelta,
    const std::string& warehouseName) {
    logUserAction("update stock productId=" + std::to_string(productId) +
        " delta=" + std::to_string(signedDelta) + " warehouse=" + warehouseName);
    try {
        auto& warehouse = mediator_.getWarehouse(warehouseName);
        warehouse.updateStock(productId, signedDelta);

        std::ostringstream oss;
        oss << "[OK] Updated stock for product ID " << productId << " in '" << warehouseName
            << "' (delta " << (signedDelta >= 0 ? "+" : "") << signedDelta << ")"
            << " | Physical: " << warehouse.getPhysicalQuantity(productId)
            << " | Reserved: " << warehouse.getReservedQuantity(productId)
            << " | Available: " << warehouse.getAvailableQuantity(productId);
        return oss.str();
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

std::string ShopFacade::transferProduct(int productId,
    int quantity,
    const std::string& fromWarehouse,
    const std::string& toWarehouse) {
    logUserAction("transfer productId=" + std::to_string(productId) +
        " qty=" + std::to_string(quantity) + " " + fromWarehouse + " -> " + toWarehouse);
    try {
        auto& src = mediator_.getWarehouse(fromWarehouse);
        auto& dst = mediator_.getWarehouse(toWarehouse);
        src.transferTo(dst, productId, quantity);

        std::ostringstream oss;
        oss << "[OK] Transferred " << quantity << " pcs of product ID " << productId
            << " from '" << fromWarehouse << "' to '" << toWarehouse << "'";
        return oss.str();
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

std::string ShopFacade::removeProduct(int productId, const std::string& warehouseName) {
    logUserAction("remove product productId=" + std::to_string(productId) + " warehouse=" + warehouseName);
    try {
        mediator_.getWarehouse(warehouseName).removeProduct(productId);
        return "[OK] Removed product ID " + std::to_string(productId) + " from '" + warehouseName + "'";
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

std::string ShopFacade::createOrder(const std::string& clientId,
    const std::vector<std::pair<int, int>>& items,
    const std::string& deliveryType,
    const std::string& region,
    const std::string& discountCode,
    const std::string& warehouseName) {
    std::ostringstream action;
    action << "create order client='" << clientId << "' items=[";
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (i > 0) action << ",";
        action << items[i].first << ":" << items[i].second;
    }
    action << "] delivery=" << deliveryType << " region=" << region << " discount=" << discountCode;
    logUserAction(action.str());

    try {
        auto order = mediator_.createOrder(clientId, items, deliveryType, region, discountCode, warehouseName);
        if (order->getId() >= nextOrderIdToInspect_) {
            nextOrderIdToInspect_ = order->getId() + 1;
        }

        std::ostringstream oss;
        oss << "[OK] Order #" << order->getId() << " created (status: Pending, stock reserved):\n"
            << *order;
        return oss.str();
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

std::string ShopFacade::confirmPayment(int orderId) {
    logUserAction("confirm payment orderId=" + std::to_string(orderId));
    try {
        mediator_.confirmPayment(orderId);
        auto order = mediator_.getOrderManager().findOrderById(orderId);
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2);
        oss << "[OK] Payment confirmed for Order #" << orderId
            << " | Status: " << orderStatusToString(order->getStatus())
            << " | Fixed total: " << Lab1Adapter::priceToRubles(order->getFinalPrice()) << " rub";
        return oss.str();
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

std::string ShopFacade::shipOrder(int orderId) {
    logUserAction("ship order orderId=" + std::to_string(orderId));
    try {
        mediator_.shipOrder(orderId);
        return "[OK] Order #" + std::to_string(orderId) + " shipped (stock deducted from warehouse)";
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

std::string ShopFacade::deliverOrder(int orderId) {
    logUserAction("deliver order orderId=" + std::to_string(orderId));
    try {
        mediator_.deliverOrder(orderId);
        return "[OK] Order #" + std::to_string(orderId) + " delivered (active order slot released)";
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

std::string ShopFacade::cancelOrder(int orderId) {
    logUserAction("cancel order orderId=" + std::to_string(orderId));
    try {
        mediator_.cancelOrder(orderId);
        return "[OK] Order #" + std::to_string(orderId) + " cancelled (reserved stock restored)";
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

std::string ShopFacade::showProducts(const std::string& warehouseName) const {
    logUserAction(warehouseName.empty() ? "show products" : "show products " + warehouseName);
    try {
        if (!warehouseName.empty()) {
            return mediator_.getWarehouse(warehouseName).toString();
        }
        std::ostringstream oss;
        for (const auto& name : mediator_.getWarehouseNames()) {
            oss << mediator_.getWarehouse(name).toString();
        }
        return oss.str();
    }
    catch (const std::exception& ex) {
        logError(ex.what());
        throw;
    }
}

std::string ShopFacade::showOrders() const {
    logUserAction("show orders");
    const auto& manager = mediator_.getOrderManager();
    std::ostringstream oss;
    oss << "=== Orders List (Total: " << manager.getTotalOrdersCount() << ") ===\n";
    bool foundAny = false;
    for (int id = 1; id < nextOrderIdToInspect_ + 20; ++id) {
        auto order = manager.findOrderById(id);
        if (order) {
            foundAny = true;
            oss << *order << "\n";
        }
    }
    if (!foundAny) {
        oss << "  (no orders yet)\n";
    }
    return oss.str();
}

std::string ShopFacade::showStatistics() const {
    logUserAction("show statistics");
    const auto& manager = mediator_.getOrderManager();
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    oss << "=== Shop Statistics ===\n"
        << "Total orders created: " << manager.getTotalOrdersCount() << "\n"
        << "Unique clients:       " << manager.getUniqueClientsCount() << "\n"
        << "Gross revenue:        " << Lab1Adapter::priceToRubles(manager.getGrossRevenue()) << " rub\n"
        << "Total refunds:        " << Lab1Adapter::priceToRubles(manager.getTotalRefunds()) << " rub\n"
        << "Net turnover:         " << Lab1Adapter::priceToRubles(manager.getTotalRevenue()) << " rub\n";
    return oss.str();
}

std::string ShopFacade::getHelp() const {
    return
        "=== Available Commands ===\n"
        "1. Logging configuration (LoggingProxy + Format Adapters):\n"
        "   set_logger <console|file|null> [Filename]\n"
        "   set_format <text|json|csv>\n"
        "2. Product & Warehouse management:\n"
        "   add product <Type> \"<Name>\" <PriceRub> <Qty> [WeightKg] [Warehouse]\n"
        "       Types: Smartphone, Laptop, TShirt, Jacket, Milk, Bread\n"
        "   set price <ProductId> <NewPriceRub> [Warehouse]   (alias: change price)\n"
        "   update stock <ProductId> <SignedDelta> [Warehouse]\n"
        "   transfer <ProductId> <Qty> <FromWarehouse> <ToWarehouse>\n"
        "   remove product <ProductId> [Warehouse]\n"
        "3. Order management:\n"
        "   create order \"<ClientId>\" <Id:Qty[,Id:Qty...]> <courier|pickup|post> [Region] [Discount] [Warehouse]\n"
        "   confirm payment <OrderId>\n"
        "   ship order <OrderId>\n"
        "   deliver order <OrderId>\n"
        "   cancel order <OrderId>\n"
        "4. Information:\n"
        "   show products [Warehouse]   (alias: show warehouse)\n"
        "   show orders\n"
        "   show statistics             (alias: status)\n"
        "   help | exit\n";
}