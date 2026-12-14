#include "ShopLoader.h"
#include "FileValidator.h"

#include <cctype>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {

    struct JsonValue {
        enum class Type { Null, Bool, Number, String, Array, Object };

        Type type = Type::Null;
        bool boolVal = false;
        double numVal = 0.0;
        std::string strVal;
        std::vector<JsonValue> arrayVal;
        std::map<std::string, JsonValue> objectVal;

        const JsonValue& requireField(const std::string& key) const {
            if (type != Type::Object) {
                throw std::runtime_error("JSON format error: expected object");
            }
            auto it = objectVal.find(key);
            if (it == objectVal.end()) {
                throw std::runtime_error("JSON format error: missing required field '" + key + "'");
            }
            return it->second;
        }

        std::string asString(const std::string& ctx) const {
            if (type != Type::String) {
                throw std::runtime_error("JSON type error: expected string for '" + ctx + "'");
            }
            return strVal;
        }

        double asDouble(const std::string& ctx) const {
            if (type != Type::Number) {
                throw std::runtime_error("JSON type error: expected number for '" + ctx + "'");
            }
            return numVal;
        }

        int asInt(const std::string& ctx) const {
            if (type != Type::Number) {
                throw std::runtime_error("JSON type error: expected integer for '" + ctx + "'");
            }
            return static_cast<int>(numVal);
        }

        bool asBool(const std::string& ctx) const {
            if (type != Type::Bool) {
                throw std::runtime_error("JSON type error: expected boolean for '" + ctx + "'");
            }
            return boolVal;
        }

        const std::vector<JsonValue>& asArray(const std::string& ctx) const {
            if (type != Type::Array) {
                throw std::runtime_error("JSON type error: expected array for '" + ctx + "'");
            }
            return arrayVal;
        }
    };

    class StrictJsonParser {
    public:
        explicit StrictJsonParser(const std::string& src) : src_(src), pos_(0) {}

        JsonValue parseRoot() {
            skipWhitespace();
            JsonValue val = parseValue();
            skipWhitespace();
            if (pos_ != src_.size()) {
                throw std::runtime_error("JSON parse error: unexpected trailing characters");
            }
            return val;
        }

    private:
        const std::string& src_;
        size_t pos_;

        void skipWhitespace() {
            while (pos_ < src_.size() && std::isspace(static_cast<unsigned char>(src_[pos_]))) {
                ++pos_;
            }
        }

        char peek() const {
            if (pos_ >= src_.size()) {
                throw std::runtime_error("JSON parse error: unexpected end of input");
            }
            return src_[pos_];
        }

        char get() {
            char c = peek();
            ++pos_;
            return c;
        }

        JsonValue parseValue() {
            skipWhitespace();
            char c = peek();
            if (c == '{') return parseObject();
            if (c == '[') return parseArray();
            if (c == '"') {
                JsonValue v;
                v.type = JsonValue::Type::String;
                v.strVal = parseString();
                return v;
            }
            if (c == 't' || c == 'f') return parseBool();
            if (c == 'n') return parseNull();
            if (c == '-' || std::isdigit(static_cast<unsigned char>(c))) return parseNumber();

            throw std::runtime_error(std::string("JSON parse error: unexpected token '") + c + "'");
        }

        std::string parseString() {
            if (get() != '"') {
                throw std::runtime_error("JSON parse error: expected '\"'");
            }
            std::string out;
            while (true) {
                char c = get();
                if (c == '"') {
                    return out;
                }
                if (c == '\\') {
                    char esc = get();
                    switch (esc) {
                    case '"':  out.push_back('"');  break;
                    case '\\': out.push_back('\\'); break;
                    case '/':  out.push_back('/');  break;
                    case 'b':  out.push_back('\b'); break;
                    case 'f':  out.push_back('\f'); break;
                    case 'n':  out.push_back('\n'); break;
                    case 'r':  out.push_back('\r'); break;
                    case 't':  out.push_back('\t'); break;
                    default:   out.push_back(esc);  break;
                    }
                }
                else {
                    out.push_back(c);
                }
            }
        }

        JsonValue parseNumber() {
            size_t start = pos_;
            if (src_[pos_] == '-') ++pos_;
            while (pos_ < src_.size() && std::isdigit(static_cast<unsigned char>(src_[pos_]))) ++pos_;
            if (pos_ < src_.size() && src_[pos_] == '.') {
                ++pos_;
                while (pos_ < src_.size() && std::isdigit(static_cast<unsigned char>(src_[pos_]))) ++pos_;
            }
            if (pos_ < src_.size() && (src_[pos_] == 'e' || src_[pos_] == 'E')) {
                ++pos_;
                if (pos_ < src_.size() && (src_[pos_] == '+' || src_[pos_] == '-')) ++pos_;
                while (pos_ < src_.size() && std::isdigit(static_cast<unsigned char>(src_[pos_]))) ++pos_;
            }

            std::string numStr = src_.substr(start, pos_ - start);
            JsonValue v;
            v.type = JsonValue::Type::Number;
            try {
                v.numVal = std::stod(numStr);
            }
            catch (...) {
                throw std::runtime_error("JSON parse error: invalid number '" + numStr + "'");
            }
            return v;
        }

        JsonValue parseBool() {
            JsonValue v;
            v.type = JsonValue::Type::Bool;
            if (src_.compare(pos_, 4, "true") == 0) {
                pos_ += 4;
                v.boolVal = true;
                return v;
            }
            if (src_.compare(pos_, 5, "false") == 0) {
                pos_ += 5;
                v.boolVal = false;
                return v;
            }
            throw std::runtime_error("JSON parse error: invalid boolean literal");
        }

        JsonValue parseNull() {
            if (src_.compare(pos_, 4, "null") == 0) {
                pos_ += 4;
                return JsonValue{};
            }
            throw std::runtime_error("JSON parse error: invalid null literal");
        }

        JsonValue parseArray() {
            get();
            JsonValue v;
            v.type = JsonValue::Type::Array;
            skipWhitespace();
            if (peek() == ']') {
                get();
                return v;
            }
            while (true) {
                v.arrayVal.push_back(parseValue());
                skipWhitespace();
                char next = get();
                if (next == ']') break;
                if (next != ',') {
                    throw std::runtime_error("JSON parse error: expected ',' or ']' in array");
                }
            }
            return v;
        }

        JsonValue parseObject() {
            get();
            JsonValue v;
            v.type = JsonValue::Type::Object;
            skipWhitespace();
            if (peek() == '}') {
                get();
                return v;
            }
            while (true) {
                skipWhitespace();
                std::string key = parseString();
                skipWhitespace();
                if (get() != ':') {
                    throw std::runtime_error("JSON parse error: expected ':' after key '" + key + "'");
                }
                v.objectVal[key] = parseValue();
                skipWhitespace();
                char next = get();
                if (next == '}') break;
                if (next != ',') {
                    throw std::runtime_error("JSON parse error: expected ',' or '}' in object");
                }
            }
            return v;
        }
    };

    std::string trimCrLf(std::string s) {
        while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) {
            s.pop_back();
        }
        return s;
    }

} // namespace

ShopMemento ShopLoader::deserializeFromJson(const std::string& jsonText, int version, const std::string& checksum) {
    StrictJsonParser parser(jsonText);
    JsonValue root = parser.parseRoot();

    // 1. Товары
    std::vector<ProductData> products;
    for (const auto& item : root.requireField("productsData").asArray("productsData")) {
        ProductData p;
        p.id = item.requireField("id").asInt("productsData.id");
        p.name = item.requireField("name").asString("productsData.name");
        p.category = item.requireField("category").asString("productsData.category");
        p.price = item.requireField("price").asDouble("productsData.price");
        p.weight = item.requireField("weight").asDouble("productsData.weight");
        p.manufacturer = item.requireField("manufacturer").asString("productsData.manufacturer");
        p.baseCharacteristics = item.requireField("baseCharacteristics").asString("productsData.baseCharacteristics");

        if (p.id <= 0 || p.price < 0.0 || p.weight < 0.0) {
            throw std::runtime_error("Validation error: invalid product numeric fields in save file");
        }
        products.push_back(std::move(p));
    }

    // 2. Складские остатки
    std::vector<WarehouseStockData> stocks;
    for (const auto& item : root.requireField("warehouseStock").asArray("warehouseStock")) {
        WarehouseStockData s;
        s.warehouseId = item.requireField("warehouseId").asString("warehouseStock.warehouseId");
        s.productId = item.requireField("productId").asInt("warehouseStock.productId");
        s.quantity = item.requireField("quantity").asInt("warehouseStock.quantity");
        s.reservedQuantity = item.requireField("reservedQuantity").asInt("warehouseStock.reservedQuantity");

        if (s.warehouseId.empty() || s.productId <= 0 || s.quantity < 0 || s.reservedQuantity < 0) {
            throw std::runtime_error("Validation error: invalid warehouse stock entry in save file");
        }
        stocks.push_back(std::move(s));
    }

    // 3. Заказы
    std::vector<OrderData> orders;
    for (const auto& item : root.requireField("ordersData").asArray("ordersData")) {
        OrderData o;
        o.id = item.requireField("id").asInt("ordersData.id");
        o.customer = item.requireField("customer").asString("ordersData.customer");
        o.status = item.requireField("status").asString("ordersData.status");
        o.deliveryType = item.requireField("deliveryType").asString("ordersData.deliveryType");
        o.region = item.requireField("region").asString("ordersData.region");
        o.warehouseName = item.requireField("warehouseName").asString("ordersData.warehouseName");
        o.deliveryCost = item.requireField("deliveryCost").asDouble("ordersData.deliveryCost");
        o.totalAmount = item.requireField("totalAmount").asDouble("ordersData.totalAmount");
        o.createdAt = item.requireField("createdAt").asString("ordersData.createdAt");

        for (const auto& disc : item.requireField("appliedDiscounts").asArray("ordersData.appliedDiscounts")) {
            o.appliedDiscounts.push_back(disc.asString("ordersData.appliedDiscounts[]"));
        }

        for (const auto& oi : item.requireField("items").asArray("ordersData.items")) {
            OrderItemData oid;
            oid.productId = oi.requireField("productId").asInt("ordersData.items.productId");
            oid.productName = oi.requireField("productName").asString("ordersData.items.productName");
            oid.quantity = oi.requireField("quantity").asInt("ordersData.items.quantity");
            oid.priceAtOrder = oi.requireField("priceAtOrder").asDouble("ordersData.items.priceAtOrder");
            oid.unitWeight = oi.requireField("unitWeight").asDouble("ordersData.items.unitWeight");
            if (oid.productId <= 0 || oid.quantity <= 0 || oid.priceAtOrder < 0.0) {
                throw std::runtime_error("Validation error: invalid order item in save file");
            }
            o.items.push_back(std::move(oid));
        }
        orders.push_back(std::move(o));
    }

    // 4. Активные акции и скидки
    std::vector<DiscountData> discounts;
    for (const auto& item : root.requireField("activeDiscounts").asArray("activeDiscounts")) {
        DiscountData d;
        d.type = item.requireField("type").asString("activeDiscounts.type");
        d.percent = item.requireField("percent").asDouble("activeDiscounts.percent");
        d.cashbackRate = item.requireField("cashbackRate").asDouble("activeDiscounts.cashbackRate");
        d.isActive = item.requireField("isActive").asBool("activeDiscounts.isActive");
        d.validUntil = item.requireField("validUntil").asString("activeDiscounts.validUntil");
        discounts.push_back(std::move(d));
    }

    // 5. Настройки магазина
    const auto& cfgObj = root.requireField("shopSettings");
    ShopSettingsData settings;
    settings.maxActiveOrders = cfgObj.requireField("maxActiveOrders").asInt("shopSettings.maxActiveOrders");
    settings.warehouseLoadLimit = cfgObj.requireField("warehouseLoadLimit").asInt("shopSettings.warehouseLoadLimit");
    settings.defaultDeliveryType = cfgObj.requireField("defaultDeliveryType").asString("shopSettings.defaultDeliveryType");
    settings.region = cfgObj.requireField("region").asString("shopSettings.region");
    settings.vatRate = cfgObj.requireField("vatRate").asDouble("shopSettings.vatRate");

    if (settings.maxActiveOrders <= 0 || settings.warehouseLoadLimit <= 0 || settings.vatRate < 0.0) {
        throw std::runtime_error("Validation error: invalid shop settings in save file");
    }

    return ShopMemento(std::move(products),
        std::move(stocks),
        std::move(orders),
        std::move(discounts),
        std::move(settings),
        version,
        checksum);
}

ShopMemento ShopLoader::load(const std::string& filename) const {
    if (!FileValidator::validate(filename)) {
        throw std::runtime_error("ShopLoader: file validation failed (invalid signature, version, or CRC32 checksum) for '" + filename + "'");
    }

    // RAII: открытие файла для чтения полезной нагрузки
    std::ifstream file(filename, std::ios::in | std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("ShopLoader: failed to open validated file '" + filename + "'");
    }

    std::string sigLine;
    std::string verLine;
    std::string crcLine;
    if (!std::getline(file, sigLine) ||
        !std::getline(file, verLine) ||
        !std::getline(file, crcLine)) {
        throw std::runtime_error("ShopLoader: corrupted header in '" + filename + "'");
    }

    int version = std::stoi(trimCrLf(std::move(verLine)));
    std::string checksum = trimCrLf(std::move(crcLine));

    std::ostringstream jsonBuffer;
    jsonBuffer << file.rdbuf();
    if (file.bad()) {
        throw std::runtime_error("ShopLoader: I/O error while reading '" + filename + "'");
    }

    return deserializeFromJson(jsonBuffer.str(), version, checksum);
}