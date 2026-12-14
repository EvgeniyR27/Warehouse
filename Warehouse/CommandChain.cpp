#include "CommandChain.h"

#include <cctype>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace {

    std::vector<std::pair<int, int>> parseOrderItemsToken(const std::string& spec) {
        std::vector<std::pair<int, int>> result;
        std::stringstream ss(spec);
        std::string entry;

        while (std::getline(ss, entry, ',')) {
            if (entry.empty()) {
                continue;
            }
            size_t colonPos = entry.find(':');
            if (colonPos == std::string::npos) {
                int productId = std::stoi(entry);
                result.emplace_back(productId, 1);
            }
            else {
                int productId = std::stoi(entry.substr(0, colonPos));
                int quantity = std::stoi(entry.substr(colonPos + 1));
                result.emplace_back(productId, quantity);
            }
        }

        if (result.empty()) {
            throw std::runtime_error("Order must contain at least one item");
        }
        return result;
    }

    bool isWarehouseName(const std::string& token) {
        return token == "Main" || token == "Reserve";
    }

} // namespace

void CommandHandler::setNext(std::unique_ptr<CommandHandler> next) {
    next_ = std::move(next);
}

// --- 1. LoggingCommandHandler ---

std::unique_ptr<Command> LoggingCommandHandler::handle(const std::vector<std::string>& tokens, size_t argIdx) {
    if (argIdx >= tokens.size()) {
        return nullptr;
    }

    if (tokens[argIdx] == "set_logger") {
        if (tokens.size() < argIdx + 2 || tokens.size() > argIdx + 3) {
            throw std::runtime_error("Usage: set_logger <console|file|null> [filename]");
        }
        std::string type = tokens[argIdx + 1];
        std::string filename = (tokens.size() == argIdx + 3) ? tokens[argIdx + 2] : "shop_logs.txt";
        return std::make_unique<SetLoggerCommand>(std::move(type), std::move(filename));
    }

    if (tokens[argIdx] == "set_format") {
        if (tokens.size() != argIdx + 2) {
            throw std::runtime_error("Usage: set_format <text|json|csv>");
        }
        return std::make_unique<SetFormatCommand>(tokens[argIdx + 1]);
    }

    return next_ ? next_->handle(tokens, argIdx) : nullptr;
}

// --- 2. SaveShopHandler ---

std::unique_ptr<Command> SaveShopHandler::handle(const std::vector<std::string>& tokens, size_t argIdx) {
    if (argIdx < tokens.size() && tokens[argIdx] == "save") {
        if (tokens.size() > argIdx + 2) {
            throw std::runtime_error("Usage: save [filename]");
        }
        std::string filename = (tokens.size() == argIdx + 2) ? tokens[argIdx + 1] : "shop_save.sav";
        return std::make_unique<SaveShopCommand>(std::move(filename));
    }
    return next_ ? next_->handle(tokens, argIdx) : nullptr;
}

// --- 3. LoadShopHandler ---

std::unique_ptr<Command> LoadShopHandler::handle(const std::vector<std::string>& tokens, size_t argIdx) {
    if (argIdx < tokens.size() && tokens[argIdx] == "load") {
        if (tokens.size() != argIdx + 2) {
            throw std::runtime_error("Usage: load <filename>");
        }
        return std::make_unique<LoadShopCommand>(tokens[argIdx + 1]);
    }
    return next_ ? next_->handle(tokens, argIdx) : nullptr;
}

// --- 4. ProductCommandHandler ---

std::unique_ptr<Command> ProductCommandHandler::handle(const std::vector<std::string>& tokens, size_t argIdx) {
    if (argIdx >= tokens.size()) {
        return nullptr;
    }

    // add product <Category> "<Name>" <Price> <Qty> [Weight] [Warehouse] [Manufacturer] [Characteristics]
    if (tokens.size() >= argIdx + 6 && tokens[argIdx] == "add" && tokens[argIdx + 1] == "product") {
        std::string category = tokens[argIdx + 2];
        std::string name = tokens[argIdx + 3];
        double price = std::stod(tokens[argIdx + 4]);
        int quantity = std::stoi(tokens[argIdx + 5]);

        double weight = 0.2;
        std::string warehouse = "Main";
        std::string manufacturer = "Generic";
        std::string characteristics = "Standard";

        size_t idx = argIdx + 6;
        if (idx < tokens.size() && !isWarehouseName(tokens[idx])) {
            weight = std::stod(tokens[idx]);
            ++idx;
        }
        if (idx < tokens.size()) {
            warehouse = tokens[idx++];
        }
        if (idx < tokens.size()) {
            manufacturer = tokens[idx++];
        }
        if (idx < tokens.size()) {
            characteristics = tokens[idx++];
        }

        return std::make_unique<AddProductCommand>(
            std::move(category), std::move(name), price, quantity, weight,
            std::move(warehouse), std::move(manufacturer), std::move(characteristics));
    }

    // set price <id> <newPrice> [warehouse]  »À»  change price <id> <newPrice> [warehouse]
    if (tokens.size() >= argIdx + 4 &&
        (tokens[argIdx] == "set" || tokens[argIdx] == "change") &&
        tokens[argIdx + 1] == "price") {
        int id = std::stoi(tokens[argIdx + 2]);
        double newPrice = std::stod(tokens[argIdx + 3]);
        std::string warehouse = (tokens.size() >= argIdx + 5) ? tokens[argIdx + 4] : "Main";
        return std::make_unique<SetPriceCommand>(id, newPrice, std::move(warehouse));
    }

    // update stock <id> <delta> [warehouse]
    if (tokens.size() >= argIdx + 4 && tokens[argIdx] == "update" && tokens[argIdx + 1] == "stock") {
        int id = std::stoi(tokens[argIdx + 2]);
        int delta = std::stoi(tokens[argIdx + 3]);
        std::string warehouse = (tokens.size() >= argIdx + 5) ? tokens[argIdx + 4] : "Main";
        return std::make_unique<UpdateStockCommand>(id, delta, std::move(warehouse));
    }

    // remove product <id> [warehouse]
    if (tokens.size() >= argIdx + 3 && tokens[argIdx] == "remove" && tokens[argIdx + 1] == "product") {
        int id = std::stoi(tokens[argIdx + 2]);
        std::string warehouse = (tokens.size() >= argIdx + 4) ? tokens[argIdx + 3] : "Main";
        return std::make_unique<RemoveProductCommand>(id, std::move(warehouse));
    }

    // transfer <id> <qty> <from> <to>
    if (tokens.size() == argIdx + 5 && tokens[argIdx] == "transfer") {
        int id = std::stoi(tokens[argIdx + 1]);
        int qty = std::stoi(tokens[argIdx + 2]);
        return std::make_unique<TransferProductCommand>(id, qty, tokens[argIdx + 3], tokens[argIdx + 4]);
    }

    return next_ ? next_->handle(tokens, argIdx) : nullptr;
}

// --- 5. OrderCommandHandler ---

std::unique_ptr<Command> OrderCommandHandler::handle(const std::vector<std::string>& tokens, size_t argIdx) {
    if (argIdx >= tokens.size()) {
        return nullptr;
    }

    // create order "<customer>" <id[:qty],...> <delivery> [region] [discount] [warehouse]
    if (tokens.size() >= argIdx + 5 && tokens[argIdx] == "create" && tokens[argIdx + 1] == "order") {
        std::string customer = tokens[argIdx + 2];
        auto items = parseOrderItemsToken(tokens[argIdx + 3]);
        std::string deliveryType = tokens[argIdx + 4];
        std::string region = (tokens.size() >= argIdx + 6) ? tokens[argIdx + 5] : "Moscow";
        std::string discount = (tokens.size() >= argIdx + 7) ? tokens[argIdx + 6] : "none";
        std::string warehouse = (tokens.size() >= argIdx + 8) ? tokens[argIdx + 7] : "Main";

        return std::make_unique<CreateOrderCommand>(
            std::move(customer), std::move(items), std::move(deliveryType),
            std::move(region), std::move(discount), std::move(warehouse));
    }

    // confirm payment <orderId> / pay order <orderId>
    if (tokens.size() == argIdx + 3 &&
        ((tokens[argIdx] == "confirm" && tokens[argIdx + 1] == "payment") ||
            (tokens[argIdx] == "pay" && tokens[argIdx + 1] == "order"))) {
        return std::make_unique<ConfirmPaymentCommand>(std::stoi(tokens[argIdx + 2]));
    }

    // ship order <orderId>
    if (tokens.size() == argIdx + 3 && tokens[argIdx] == "ship" && tokens[argIdx + 1] == "order") {
        return std::make_unique<ShipOrderCommand>(std::stoi(tokens[argIdx + 2]));
    }

    // deliver order <orderId>
    if (tokens.size() == argIdx + 3 && tokens[argIdx] == "deliver" && tokens[argIdx + 1] == "order") {
        return std::make_unique<DeliverOrderCommand>(std::stoi(tokens[argIdx + 2]));
    }

    // cancel order <orderId>
    if (tokens.size() == argIdx + 3 && tokens[argIdx] == "cancel" && tokens[argIdx + 1] == "order") {
        return std::make_unique<CancelOrderCommand>(std::stoi(tokens[argIdx + 2]));
    }

    // activate discount <type> [value] [validUntil]
    if (tokens.size() >= argIdx + 3 && tokens[argIdx] == "activate" && tokens[argIdx + 1] == "discount") {
        std::string type = tokens[argIdx + 2];
        double value = (tokens.size() >= argIdx + 4) ? std::stod(tokens[argIdx + 3]) : 0.0;
        std::string validUntil = (tokens.size() >= argIdx + 5) ? tokens[argIdx + 4] : "2026-12-31";
        return std::make_unique<ActivateDiscountCommand>(std::move(type), value, std::move(validUntil));
    }

    return next_ ? next_->handle(tokens, argIdx) : nullptr;
}

// --- 6. QueryCommandHandler ---

std::unique_ptr<Command> QueryCommandHandler::handle(const std::vector<std::string>& tokens, size_t argIdx) {
    if (argIdx >= tokens.size()) {
        return nullptr;
    }

    if (tokens[argIdx] == "show" && tokens.size() >= argIdx + 2) {
        if (tokens[argIdx + 1] == "products" || tokens[argIdx + 1] == "warehouse") {
            std::string warehouse = (tokens.size() >= argIdx + 3) ? tokens[argIdx + 2] : "";
            return std::make_unique<ShowProductsCommand>(std::move(warehouse));
        }
        if (tokens[argIdx + 1] == "orders") {
            return std::make_unique<ShowOrdersCommand>();
        }
        if (tokens[argIdx + 1] == "status") {
            return std::make_unique<ShowStatusCommand>(false);
        }
        if (tokens[argIdx + 1] == "statistics") {
            return std::make_unique<ShowStatusCommand>(true);
        }
    }

    if (tokens[argIdx] == "status") {
        return std::make_unique<ShowStatusCommand>(false);
    }

    if (tokens[argIdx] == "statistics") {
        return std::make_unique<ShowStatusCommand>(true);
    }

    return next_ ? next_->handle(tokens, argIdx) : nullptr;
}

// --- CommandParserChain ---

CommandParserChain::CommandParserChain() {
    auto loggingHandler = std::make_unique<LoggingCommandHandler>();
    auto saveHandler = std::make_unique<SaveShopHandler>();
    auto loadHandler = std::make_unique<LoadShopHandler>();
    auto productHandler = std::make_unique<ProductCommandHandler>();
    auto orderHandler = std::make_unique<OrderCommandHandler>();
    auto queryHandler = std::make_unique<QueryCommandHandler>();

    orderHandler->setNext(std::move(queryHandler));
    productHandler->setNext(std::move(orderHandler));
    loadHandler->setNext(std::move(productHandler));
    saveHandler->setNext(std::move(loadHandler));
    loggingHandler->setNext(std::move(saveHandler));

    head_ = std::move(loggingHandler);
}

std::vector<std::string> CommandParserChain::tokenize(const std::string& line) {
    std::vector<std::string> tokens;
    std::string current;
    bool inQuotes = false;

    for (char ch : line) {
        if (ch == '"') {
            inQuotes = !inQuotes;
        }
        else if (!inQuotes && std::isspace(static_cast<unsigned char>(ch))) {
            if (!current.empty()) {
                tokens.push_back(std::move(current));
                current.clear();
            }
        }
        else {
            current.push_back(ch);
        }
    }

    if (inQuotes) {
        throw std::runtime_error("Syntax error: unclosed quote in command");
    }
    if (!current.empty()) {
        tokens.push_back(std::move(current));
    }
    return tokens;
}

std::unique_ptr<Command> CommandParserChain::parse(const std::string& commandLine) const {
    auto tokens = tokenize(commandLine);
    if (tokens.empty() || !head_) {
        return nullptr;
    }
    return head_->handle(tokens, 0);
}