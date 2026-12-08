#include "ShopFacade.h"
#include <iomanip>
#include <sstream>

std::string ShopFacade::addProduct(const std::string& type,
    int id,
    const std::string& name,
    double priceRubles,
    int quantity,
    double weightKg,
    const std::string& warehouseName) {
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

std::string ShopFacade::updateProductPrice(int productId,
    double newPriceRubles,
    const std::string& warehouseName) {
    Price newPrice = Lab1Adapter::makePriceFromRubles(newPriceRubles);
    mediator_.getWarehouse(warehouseName).updatePrice(productId, newPrice);

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    oss << "[OK] Updated price for product ID " << productId
        << " in '" << warehouseName << "' to " << newPriceRubles << " rub";
    return oss.str();
}

std::string ShopFacade::updateProductStock(int productId,
    int signedDelta,
    const std::string& warehouseName) {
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

std::string ShopFacade::transferProduct(int productId,
    int quantity,
    const std::string& fromWarehouse,
    const std::string& toWarehouse) {
    auto& src = mediator_.getWarehouse(fromWarehouse);
    auto& dst = mediator_.getWarehouse(toWarehouse);
    src.transferTo(dst, productId, quantity);

    std::ostringstream oss;
    oss << "[OK] Transferred " << quantity << " pcs of product ID " << productId
        << " from '" << fromWarehouse << "' to '" << toWarehouse << "'";
    return oss.str();
}

std::string ShopFacade::removeProduct(int productId, const std::string& warehouseName) {
    mediator_.getWarehouse(warehouseName).removeProduct(productId);
    return "[OK] Removed product ID " + std::to_string(productId) + " from '" + warehouseName + "'";
}

std::string ShopFacade::createOrder(const std::string& clientId,
    const std::vector<std::pair<int, int>>& items,
    const std::string& deliveryType,
    const std::string& region,
    const std::string& discountCode,
    const std::string& warehouseName) {
    auto order = mediator_.createOrder(clientId, items, deliveryType, region, discountCode, warehouseName);
    if (order->getId() >= nextOrderIdToInspect_) {
        nextOrderIdToInspect_ = order->getId() + 1;
    }

    std::ostringstream oss;
    oss << "[OK] Order #" << order->getId() << " created (status: Pending, stock reserved):\n"
        << *order;
    return oss.str();
}

std::string ShopFacade::confirmPayment(int orderId) {
    mediator_.confirmPayment(orderId);
    auto order = mediator_.getOrderManager().findOrderById(orderId);
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    oss << "[OK] Payment confirmed for Order #" << orderId
        << " | Status: " << orderStatusToString(order->getStatus())
        << " | Fixed total: " << Lab1Adapter::priceToRubles(order->getFinalPrice()) << " rub";
    return oss.str();
}

std::string ShopFacade::shipOrder(int orderId) {
    mediator_.shipOrder(orderId);
    return "[OK] Order #" + std::to_string(orderId) + " shipped (stock deducted from warehouse)";
}

std::string ShopFacade::deliverOrder(int orderId) {
    mediator_.deliverOrder(orderId);
    return "[OK] Order #" + std::to_string(orderId) + " delivered (active order slot released)";
}

std::string ShopFacade::cancelOrder(int orderId) {
    mediator_.cancelOrder(orderId);
    return "[OK] Order #" + std::to_string(orderId) + " cancelled (reserved stock restored)";
}

std::string ShopFacade::showProducts(const std::string& warehouseName) const {
    if (!warehouseName.empty()) {
        return mediator_.getWarehouse(warehouseName).toString();
    }
    std::ostringstream oss;
    for (const auto& name : mediator_.getWarehouseNames()) {
        oss << mediator_.getWarehouse(name).toString();
    }
    return oss.str();
}

std::string ShopFacade::showOrders() const {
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
        "1. Product & Warehouse management:\n"
        "   add product <Type> \"<Name>\" <PriceRub> <Qty> [WeightKg] [Warehouse]\n"
        "       Types: Smartphone, Laptop, TShirt, Jacket, Milk, Bread\n"
        "   set price <ProductId> <NewPriceRub> [Warehouse]\n"
        "   update stock <ProductId> <SignedDelta> [Warehouse]   (e.g. +5 or -2)\n"
        "   transfer <ProductId> <Qty> <FromWarehouse> <ToWarehouse>\n"
        "   remove product <ProductId> [Warehouse]\n"
        "2. Order management:\n"
        "   create order \"<ClientId>\" <Id:Qty[,Id:Qty...]> <courier|pickup|post> [Region] [Discount] [Warehouse]\n"
        "       Discounts: none, percent10, cashback5, freedelivery, gift, all\n"
        "   confirm payment <OrderId>\n"
        "   ship order <OrderId>\n"
        "   deliver order <OrderId>\n"
        "   cancel order <OrderId>\n"
        "3. Information:\n"
        "   show products [Warehouse]\n"
        "   show orders\n"
        "   show statistics\n"
        "   help\n"
        "   exit\n";
}