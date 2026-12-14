#include "ShopSaver.h"
#include "FileValidator.h"
#include "ShopFacade.h"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace {
    std::string escapeJsonString(const std::string& input) {
        std::ostringstream oss;
        for (unsigned char ch : input) {
            switch (ch) {
            case '\"': oss << "\\\""; break;
            case '\\': oss << "\\\\"; break;
            case '\b': oss << "\\b";  break;
            case '\f': oss << "\\f";  break;
            case '\n': oss << "\\n";  break;
            case '\r': oss << "\\r";  break;
            case '\t': oss << "\\t";  break;
            default:
                if (ch < 0x20) {
                    oss << "\\u" << std::hex << std::setw(4) << std::setfill('0')
                        << static_cast<int>(ch) << std::dec;
                }
                else {
                    oss << static_cast<char>(ch);
                }
                break;
            }
        }
        return oss.str();
    }
} // namespace

std::string ShopSaver::serializeToJson(const ShopMemento& memento) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    oss << "{\n";

    // 1. Каталог товаров
    oss << "  \"productsData\": [\n";
    const auto& products = memento.getProductsData();
    for (size_t i = 0; i < products.size(); ++i) {
        const auto& p = products[i];
        oss << "    {\n"
            << "      \"id\": " << p.id << ",\n"
            << "      \"name\": \"" << escapeJsonString(p.name) << "\",\n"
            << "      \"category\": \"" << escapeJsonString(p.category) << "\",\n"
            << "      \"price\": " << p.price << ",\n"
            << "      \"weight\": " << p.weight << ",\n"
            << "      \"manufacturer\": \"" << escapeJsonString(p.manufacturer) << "\",\n"
            << "      \"baseCharacteristics\": \"" << escapeJsonString(p.baseCharacteristics) << "\"\n"
            << "    }" << (i + 1 < products.size() ? "," : "") << "\n";
    }
    oss << "  ],\n";

    // 2. Складские остатки
    oss << "  \"warehouseStock\": [\n";
    const auto& stocks = memento.getWarehouseStock();
    for (size_t i = 0; i < stocks.size(); ++i) {
        const auto& s = stocks[i];
        oss << "    {\n"
            << "      \"warehouseId\": \"" << escapeJsonString(s.warehouseId) << "\",\n"
            << "      \"productId\": " << s.productId << ",\n"
            << "      \"quantity\": " << s.quantity << ",\n"
            << "      \"reservedQuantity\": " << s.reservedQuantity << "\n"
            << "    }" << (i + 1 < stocks.size() ? "," : "") << "\n";
    }
    oss << "  ],\n";

    // 3. Заказы
    oss << "  \"ordersData\": [\n";
    const auto& orders = memento.getOrdersData();
    for (size_t i = 0; i < orders.size(); ++i) {
        const auto& o = orders[i];
        oss << "    {\n"
            << "      \"id\": " << o.id << ",\n"
            << "      \"customer\": \"" << escapeJsonString(o.customer) << "\",\n"
            << "      \"status\": \"" << escapeJsonString(o.status) << "\",\n"
            << "      \"deliveryType\": \"" << escapeJsonString(o.deliveryType) << "\",\n"
            << "      \"region\": \"" << escapeJsonString(o.region) << "\",\n"
            << "      \"warehouseName\": \"" << escapeJsonString(o.warehouseName) << "\",\n"
            << "      \"deliveryCost\": " << o.deliveryCost << ",\n"
            << "      \"totalAmount\": " << o.totalAmount << ",\n"
            << "      \"createdAt\": \"" << escapeJsonString(o.createdAt) << "\",\n"
            << "      \"appliedDiscounts\": [";
        for (size_t d = 0; d < o.appliedDiscounts.size(); ++d) {
            oss << "\"" << escapeJsonString(o.appliedDiscounts[d]) << "\""
                << (d + 1 < o.appliedDiscounts.size() ? ", " : "");
        }
        oss << "],\n"
            << "      \"items\": [\n";
        for (size_t j = 0; j < o.items.size(); ++j) {
            const auto& item = o.items[j];
            oss << "        {\"productId\": " << item.productId
                << ", \"productName\": \"" << escapeJsonString(item.productName) << "\""
                << ", \"quantity\": " << item.quantity
                << ", \"priceAtOrder\": " << item.priceAtOrder
                << ", \"unitWeight\": " << item.unitWeight << "}"
                << (j + 1 < o.items.size() ? "," : "") << "\n";
        }
        oss << "      ]\n"
            << "    }" << (i + 1 < orders.size() ? "," : "") << "\n";
    }
    oss << "  ],\n";

    // 4. Активные акции и скидки
    oss << "  \"activeDiscounts\": [\n";
    const auto& discounts = memento.getActiveDiscounts();
    for (size_t i = 0; i < discounts.size(); ++i) {
        const auto& d = discounts[i];
        oss << "    {\n"
            << "      \"type\": \"" << escapeJsonString(d.type) << "\",\n"
            << "      \"percent\": " << d.percent << ",\n"
            << "      \"cashbackRate\": " << d.cashbackRate << ",\n"
            << "      \"isActive\": " << (d.isActive ? "true" : "false") << ",\n"
            << "      \"validUntil\": \"" << escapeJsonString(d.validUntil) << "\"\n"
            << "    }" << (i + 1 < discounts.size() ? "," : "") << "\n";
    }
    oss << "  ],\n";

    // 5. Настройки магазина
    const auto& cfg = memento.getShopSettings();
    oss << "  \"shopSettings\": {\n"
        << "    \"maxActiveOrders\": " << cfg.maxActiveOrders << ",\n"
        << "    \"warehouseLoadLimit\": " << cfg.warehouseLoadLimit << ",\n"
        << "    \"defaultDeliveryType\": \"" << escapeJsonString(cfg.defaultDeliveryType) << "\",\n"
        << "    \"region\": \"" << escapeJsonString(cfg.region) << "\",\n"
        << "    \"vatRate\": " << cfg.vatRate << "\n"
        << "  }\n";

    oss << "}";
    return oss.str();
}

void ShopSaver::saveMemento(const ShopMemento& memento, const std::string& filename) const {
    if (filename.empty()) {
        throw std::runtime_error("ShopSaver: filename cannot be empty");
    }

    std::string jsonBody = serializeToJson(memento);
    std::string checksum = FileValidator::computeCRC32(jsonBody);

    // RAII: std::ofstream открывается в конструкторе и гарантированно закрывается в деструкторе
    std::ofstream file(filename, std::ios::out | std::ios::trunc | std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("ShopSaver: failed to open file '" + filename + "' for writing");
    }

    file << FileValidator::kExpectedSignature << "\n"
        << memento.getVersion() << "\n"
        << checksum << "\n"
        << jsonBody;

    file.flush();
    if (!file.good()) {
        throw std::runtime_error("ShopSaver: write error occurred while saving '" + filename + "'");
    }
}

void ShopSaver::save(const ShopFacade& system, const std::string& filename) const {
    ShopMemento memento = system.createMemento();
    saveMemento(memento, filename);
}