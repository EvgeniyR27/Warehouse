#include "CommandChain.h"
#include <algorithm>
#include <cctype>
#include <sstream>
#include <stdexcept>

namespace {
    std::string lowerToken(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return s;
    }

    int parseIntStrict(const std::string& text, const std::string& fieldName) {
        if (text.empty()) {
            throw std::invalid_argument("Empty integer value for " + fieldName);
        }
        std::size_t pos = 0;
        int val = 0;
        try {
            val = std::stoi(text, &pos);
        }
        catch (...) {
            throw std::invalid_argument("Invalid integer '" + text + "' for " + fieldName);
        }
        if (pos != text.size()) {
            throw std::invalid_argument("Invalid integer '" + text + "' for " + fieldName);
        }
        return val;
    }

    double parseDoubleStrict(const std::string& text, const std::string& fieldName) {
        if (text.empty()) {
            throw std::invalid_argument("Empty numeric value for " + fieldName);
        }
        std::size_t pos = 0;
        double val = 0.0;
        try {
            val = std::stod(text, &pos);
        }
        catch (...) {
            throw std::invalid_argument("Invalid number '" + text + "' for " + fieldName);
        }
        if (pos != text.size()) {
            throw std::invalid_argument("Invalid number '" + text + "' for " + fieldName);
        }
        return val;
    }

    double getDefaultWeightForType(const std::string& type) {
        std::string t = lowerToken(type);
        if (t == "smartphone") return 0.2;
        if (t == "laptop")     return 2.5;
        if (t == "tshirt" || t == "t-shirt") return 0.25;
        if (t == "jacket")     return 1.5;
        if (t == "milk")       return 1.0;
        if (t == "bread")      return 0.5;
        return 1.0;
    }

    std::vector<std::pair<int, int>> parseOrderItemsList(const std::string& spec) {
        if (spec.empty()) {
            throw std::invalid_argument("Order items specification cannot be empty");
        }
        std::vector<std::pair<int, int>> result;
        std::stringstream ss(spec);
        std::string part;
        while (std::getline(ss, part, ',')) {
            auto colonPos = part.find(':');
            if (colonPos == std::string::npos) {
                throw std::invalid_argument("Invalid item format '" + part + "'. Expected <productId>:<quantity>");
            }
            std::string idStr = part.substr(0, colonPos);
            std::string qtyStr = part.substr(colonPos + 1);
            int id = parseIntStrict(idStr, "productId");
            int qty = parseIntStrict(qtyStr, "quantity");
            if (qty <= 0) {
                throw std::invalid_argument("Ordered quantity must be positive for product ID " + std::to_string(id));
            }
            result.emplace_back(id, qty);
        }
        if (result.empty()) {
            throw std::invalid_argument("No valid items found in order specification");
        }
        return result;
    }
}

void BaseCommandHandler::setNext(std::shared_ptr<ICommandHandler> next) {
    next_ = std::move(next);
}

std::unique_ptr<ICommand> BaseCommandHandler::passToNext(const std::vector<std::string>& tokens) {
    if (!next_) {
        std::string cmdName = tokens.empty() ? "" : tokens[0];
        throw std::invalid_argument("Unknown command '" + cmdName + "'. Type 'help' for command list.");
    }
    return next_->handle(tokens);
}

// --- 1. LoggingCommandHandler ---

std::unique_ptr<ICommand> LoggingCommandHandler::handle(const std::vector<std::string>& tokens) {
    if (tokens.empty()) {
        return passToNext(tokens);
    }

    std::string t0 = lowerToken(tokens[0]);
    std::string t1 = (tokens.size() > 1) ? lowerToken(tokens[1]) : "";

    // set_logger <console|file|null> [Filename]  (или set logger ...)
    if (t0 == "set_logger" || (t0 == "set" && t1 == "logger")) {
        std::size_t argIdx = (t0 == "set_logger") ? 1 : 2;
        if (tokens.size() <= argIdx || tokens.size() > argIdx + 2) {
            throw std::invalid_argument(
                "Invalid arguments for 'set_logger'. Usage: set_logger <console|file|null> [Filename]");
        }
        std::string type = tokens[argIdx];
        std::string filename = (tokens.size() == argIdx + 2) ? tokens[argIdx + 1] : "shop_logs.txt";
        return std::make_unique<SetLoggerCommand>(std::move(type), std::move(filename));
    }

    // set_format <text|json|csv>  (или set format ...)
    if (t0 == "set_format" || (t0 == "set" && t1 == "format")) {
        std::size_t argIdx = (t0 == "set_format") ? 1 : 2;
        if (tokens.size() != argIdx + 1) {
            throw std::invalid_argument(
                "Invalid arguments for 'set_format'. Usage: set_format <text|json|csv>");
        }
        return std::make_unique<SetFormatCommand>(tokens[argIdx]);
    }

    return passToNext(tokens);
}

// --- 2. ProductCommandHandler ---

std::unique_ptr<ICommand> ProductCommandHandler::handle(const std::vector<std::string>& tokens) {
    if (tokens.empty()) {
        return passToNext(tokens);
    }

    std::string t0 = lowerToken(tokens[0]);
    std::string t1 = (tokens.size() > 1) ? lowerToken(tokens[1]) : "";

    // add product <Type> "<Name>" <PriceRub> <Qty> [WeightKg] [Warehouse]
    if (t0 == "add" && t1 == "product") {
        if (tokens.size() < 6 || tokens.size() > 8) {
            throw std::invalid_argument(
                "Invalid arguments for 'add product'. Usage: add product <Type> \"<Name>\" <PriceRub> <Qty> [WeightKg] [Warehouse]");
        }
        std::string type = tokens[2];
        std::string name = tokens[3];
        double price = parseDoubleStrict(tokens[4], "PriceRub");
        int qty = parseIntStrict(tokens[5], "Qty");
        double weight = (tokens.size() >= 7)
            ? parseDoubleStrict(tokens[6], "WeightKg")
            : getDefaultWeightForType(type);
        std::string warehouse = (tokens.size() == 8) ? tokens[7] : "Main";

        int assignedId = autoProductIdCounter_++;
        return std::make_unique<AddProductCommand>(type, assignedId, name, price, qty, weight, warehouse);
    }

    // set price <ProductId> <NewPriceRub> [Warehouse]  (или change price ...)
    if ((t0 == "set" || t0 == "change") && t1 == "price") {
        if (tokens.size() < 4 || tokens.size() > 5) {
            throw std::invalid_argument(
                "Invalid arguments for 'set price'. Usage: set price <ProductId> <NewPriceRub> [Warehouse]");
        }
        int id = parseIntStrict(tokens[2], "ProductId");
        double price = parseDoubleStrict(tokens[3], "NewPriceRub");
        std::string warehouse = (tokens.size() == 5) ? tokens[4] : "Main";
        return std::make_unique<UpdatePriceCommand>(id, price, warehouse);
    }

    // update stock <ProductId> <SignedDelta> [Warehouse]
    if (t0 == "update" && t1 == "stock") {
        if (tokens.size() < 4 || tokens.size() > 5) {
            throw std::invalid_argument(
                "Invalid arguments for 'update stock'. Usage: update stock <ProductId> <SignedDelta> [Warehouse]");
        }
        int id = parseIntStrict(tokens[2], "ProductId");
        int delta = parseIntStrict(tokens[3], "SignedDelta");
        std::string warehouse = (tokens.size() == 5) ? tokens[4] : "Main";
        return std::make_unique<UpdateStockCommand>(id, delta, warehouse);
    }

    // transfer <ProductId> <Qty> <FromWarehouse> <ToWarehouse>
    if (t0 == "transfer") {
        if (tokens.size() != 5) {
            throw std::invalid_argument(
                "Invalid arguments for 'transfer'. Usage: transfer <ProductId> <Qty> <FromWarehouse> <ToWarehouse>");
        }
        int id = parseIntStrict(tokens[1], "ProductId");
        int qty = parseIntStrict(tokens[2], "Qty");
        return std::make_unique<TransferProductCommand>(id, qty, tokens[3], tokens[4]);
    }

    // remove product <ProductId> [Warehouse]
    if (t0 == "remove" && t1 == "product") {
        if (tokens.size() < 3 || tokens.size() > 4) {
            throw std::invalid_argument(
                "Invalid arguments for 'remove product'. Usage: remove product <ProductId> [Warehouse]");
        }
        int id = parseIntStrict(tokens[2], "ProductId");
        std::string warehouse = (tokens.size() == 4) ? tokens[3] : "Main";
        return std::make_unique<RemoveProductCommand>(id, warehouse);
    }

    return passToNext(tokens);
}

// --- 3. OrderCommandHandler ---

std::unique_ptr<ICommand> OrderCommandHandler::handle(const std::vector<std::string>& tokens) {
    if (tokens.empty()) {
        return passToNext(tokens);
    }

    std::string t0 = lowerToken(tokens[0]);
    std::string t1 = (tokens.size() > 1) ? lowerToken(tokens[1]) : "";

    if (t0 == "create" && t1 == "order") {
        if (tokens.size() < 5 || tokens.size() > 8) {
            throw std::invalid_argument(
                "Invalid arguments for 'create order'. Usage: create order \"<ClientId>\" <Id:Qty[,Id:Qty...]> <courier|pickup|post> [Region] [Discount] [Warehouse]");
        }
        std::string clientId = tokens[2];
        auto items = parseOrderItemsList(tokens[3]);
        std::string deliveryType = tokens[4];
        std::string region = (tokens.size() >= 6) ? tokens[5] : "Moscow";
        std::string discount = (tokens.size() >= 7) ? tokens[6] : "none";
        std::string warehouse = (tokens.size() == 8) ? tokens[7] : "Main";

        return std::make_unique<CreateOrderCommand>(
            std::move(clientId), std::move(items), std::move(deliveryType),
            std::move(region), std::move(discount), std::move(warehouse));
    }

    if (t0 == "confirm" && t1 == "payment") {
        if (tokens.size() != 3) {
            throw std::invalid_argument("Invalid arguments for 'confirm payment'. Usage: confirm payment <OrderId>");
        }
        int orderId = parseIntStrict(tokens[2], "OrderId");
        return std::make_unique<ConfirmPaymentCommand>(orderId);
    }

    if (t0 == "ship" && t1 == "order") {
        if (tokens.size() != 3) {
            throw std::invalid_argument("Invalid arguments for 'ship order'. Usage: ship order <OrderId>");
        }
        int orderId = parseIntStrict(tokens[2], "OrderId");
        return std::make_unique<ShipOrderCommand>(orderId);
    }

    if (t0 == "deliver" && t1 == "order") {
        if (tokens.size() != 3) {
            throw std::invalid_argument("Invalid arguments for 'deliver order'. Usage: deliver order <OrderId>");
        }
        int orderId = parseIntStrict(tokens[2], "OrderId");
        return std::make_unique<DeliverOrderCommand>(orderId);
    }

    if (t0 == "cancel" && t1 == "order") {
        if (tokens.size() != 3) {
            throw std::invalid_argument("Invalid arguments for 'cancel order'. Usage: cancel order <OrderId>");
        }
        int orderId = parseIntStrict(tokens[2], "OrderId");
        return std::make_unique<CancelOrderCommand>(orderId);
    }

    return passToNext(tokens);
}

// --- 4. QueryCommandHandler ---

std::unique_ptr<ICommand> QueryCommandHandler::handle(const std::vector<std::string>& tokens) {
    if (tokens.empty()) {
        return passToNext(tokens);
    }

    std::string t0 = lowerToken(tokens[0]);
    std::string t1 = (tokens.size() > 1) ? lowerToken(tokens[1]) : "";

    if (t0 == "show" && (t1 == "products" || t1 == "warehouse")) {
        if (tokens.size() > 3) {
            throw std::invalid_argument("Invalid arguments for 'show products'. Usage: show products [Warehouse]");
        }
        std::string warehouse = (tokens.size() == 3) ? tokens[2] : "";
        return std::make_unique<ShowProductsCommand>(std::move(warehouse));
    }

    if (t0 == "show" && t1 == "orders") {
        if (tokens.size() != 2) {
            throw std::invalid_argument("Invalid arguments for 'show orders'. Usage: show orders");
        }
        return std::make_unique<ShowOrdersCommand>();
    }

    if ((t0 == "show" && t1 == "statistics") || t0 == "status") {
        if ((t0 == "show" && tokens.size() != 2) || (t0 == "status" && tokens.size() != 1)) {
            throw std::invalid_argument("Invalid arguments for 'show statistics'. Usage: show statistics");
        }
        return std::make_unique<ShowStatisticsCommand>();
    }

    if (t0 == "help") {
        if (tokens.size() != 1) {
            throw std::invalid_argument("Invalid arguments for 'help'. Usage: help");
        }
        return std::make_unique<HelpCommand>();
    }

    return passToNext(tokens);
}

// --- CommandParserChain ---

CommandParserChain::CommandParserChain() {
    auto loggingHandler = std::make_shared<LoggingCommandHandler>();
    auto productHandler = std::make_shared<ProductCommandHandler>();
    auto orderHandler = std::make_shared<OrderCommandHandler>();
    auto queryHandler = std::make_shared<QueryCommandHandler>();

    loggingHandler->setNext(productHandler);
    productHandler->setNext(orderHandler);
    orderHandler->setNext(queryHandler);
    head_ = loggingHandler;
}

std::vector<std::string> CommandParserChain::tokenize(const std::string& input) {
    std::vector<std::string> tokens;
    std::string current;
    bool inQuotes = false;
    bool hasToken = false;

    for (char ch : input) {
        if (ch == '"') {
            inQuotes = !inQuotes;
            hasToken = true;
        }
        else if (!inQuotes && std::isspace(static_cast<unsigned char>(ch))) {
            if (hasToken) {
                tokens.push_back(std::move(current));
                current.clear();
                hasToken = false;
            }
        }
        else {
            current.push_back(ch);
            hasToken = true;
        }
    }

    if (inQuotes) {
        throw std::invalid_argument("Syntax error: unclosed quotation mark in command");
    }
    if (hasToken) {
        tokens.push_back(std::move(current));
    }
    return tokens;
}

std::unique_ptr<ICommand> CommandParserChain::parse(const std::string& input) const {
    auto tokens = tokenize(input);
    if (tokens.empty()) {
        return nullptr;
    }
    return head_->handle(tokens);
}