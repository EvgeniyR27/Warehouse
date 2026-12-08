#include <iostream>
#include <string>
#include "CommandChain.h"
#include "ShopFacade.h"

namespace {
    void executeCommandLine(CommandParserChain& parser, ShopFacade& facade, const std::string& line) {
        std::cout << "> " << line << "\n";
        try {
            auto cmd = parser.parse(line);
            if (cmd) {
                std::cout << cmd->execute(facade) << "\n";
            }
        }
        catch (const std::exception& ex) {
            std::cout << "[ERROR] " << ex.what() << "\n";
        }
    }
}

int main() {
    ShopFacade facade;
    CommandParserChain parser;

    std::cout << "====================================================================\n";
    std::cout << "SCENARIO 1: LAB 1 & 2 COMPATIBILITY + PRODUCT & WAREHOUSE MANAGEMENT\n";
    std::cout << "====================================================================\n";

    // Создаём товары через фабрики ЛР №1 (IDs будут назначены 200, 201, 202)
    executeCommandLine(parser, facade, "add product Laptop \"Gaming Laptop\" 80000.00 3 2.5 Main");
    executeCommandLine(parser, facade, "add product Smartphone \"Flagship Phone\" 50000.00 5 0.2 Main");
    executeCommandLine(parser, facade, "add product Jacket \"Winter Jacket\" 15000.00 4 1.8 Main");

    // Перемещение свободного остатка на второй учебный склад Reserve (использует Product::clone())
    executeCommandLine(parser, facade, "transfer 201 2 Main Reserve");
    executeCommandLine(parser, facade, "show products");

    std::cout << "====================================================================\n";
    std::cout << "SCENARIO 2: STOCK RESERVATION, INSUFFICIENT STOCK & ATOMIC ROLLBACK\n";
    std::cout << "====================================================================\n";

    // На складе Main доступно 3 ноутбука (ID 200). Заказываем 2 шт. -> успех, остаётся 1 свободный
    executeCommandLine(parser, facade, "create order \"client_ivan\" 200:2 courier Moscow all");

    // Второй заказ на оставшиеся 2 ноутбука -> отклоняется, первый заказ и остатки не портятся
    executeCommandLine(parser, facade, "create order \"client_anna\" 200:2 courier Moscow none");

    // Многопозиционный заказ: 1-я позиция (Phone ID 201: 1 шт.) есть, 2-й (Laptop ID 200: 5 шт.) не хватает
    // Атомарный откат: Phone ID 201 не остаётся частично зарезервированным!
    executeCommandLine(parser, facade, "create order \"client_oleg\" 201:1,200:5 pickup Moscow none");
    executeCommandLine(parser, facade, "show products Main");

    std::cout << "====================================================================\n";
    std::cout << "SCENARIO 3: PAYMENT, PRICE LOCK, DOUBLE PAYMENT & SHIPMENT\n";
    std::cout << "====================================================================\n";

    // Оплачиваем Order #1 и проверяем защиту от повторной оплаты
    executeCommandLine(parser, facade, "confirm payment 1");
    executeCommandLine(parser, facade, "confirm payment 1");

    // Меняем каталожную цену ноутбука после оплаты -> сумма оплаченного Order #1 не меняется
    executeCommandLine(parser, facade, "set price 200 120000.00 Main");

    // Отправляем Order #1 -> статус Shipped, физический остаток списывается со склада
    executeCommandLine(parser, facade, "ship order 1");
    executeCommandLine(parser, facade, "deliver order 1");
    executeCommandLine(parser, facade, "show products Main");
    executeCommandLine(parser, facade, "show orders");

    std::cout << "====================================================================\n";
    std::cout << "SCENARIO 4: CANCELLATION BEFORE SHIPMENT & PROXY REJECTION ON SHIP\n";
    std::cout << "====================================================================\n";

    // Создаём Order #4 (2 куртки по 15 000 руб.), оплачиваем и отменяем до отправки
    executeCommandLine(parser, facade, "create order \"client_maria\" 202:2 pickup Moscow none");
    executeCommandLine(parser, facade, "confirm payment 4");
    executeCommandLine(parser, facade, "cancel order 4");
    // Повторная отмена не восстанавливает остаток второй раз
    executeCommandLine(parser, facade, "cancel order 4");

    // Создаём тяжёлый заказ (5 смартфонов + 4 куртки = 8.2 кг — ок, но 6 смартфонов + 5 курток > 10 кг для Post)
    executeCommandLine(parser, facade, "update stock 202 +5 Main");
    executeCommandLine(parser, facade, "create order \"client_dmitry\" 202:6 courier Moscow none");
    // Меняем остаток с проверкой защиты от удаления зарезервированного товара
    executeCommandLine(parser, facade, "remove product 202 Main");
    executeCommandLine(parser, facade, "cancel order 5");
    executeCommandLine(parser, facade, "show statistics");

    std::cout << "====================================================================\n";
    std::cout << "SCENARIO 5: CHAIN OF RESPONSIBILITY ERROR HANDLING\n";
    std::cout << "====================================================================\n";

    // Неизвестная команда vs неверные аргументы известной команды vs отсутствующий ID
    executeCommandLine(parser, facade, "unknown command test");
    executeCommandLine(parser, facade, "add product Smartphone \"Broken\" not_a_price 3");
    executeCommandLine(parser, facade, "confirm payment 999");

    std::cout << "\n--- DeliveryProxy Logs (from Lab 2 Proxy) ---\n";
    for (const auto& entry : facade.getMediator().getCourierProxy()->getLogs()) {
        std::cout << entry << "\n";
    }

    std::cout << "\n====================================================================\n";
    std::cout << "INTERACTIVE MODE (type 'help' for commands or 'exit' to quit)\n";
    std::cout << "====================================================================\n";

    std::string userLine;
    while (true) {
        std::cout << "\nshop> ";
        if (!std::getline(std::cin, userLine)) {
            break;
        }
        if (userLine == "exit" || userLine == "quit") {
            break;
        }
        if (userLine.empty()) {
            continue;
        }
        try {
            auto command = parser.parse(userLine);
            if (command) {
                std::cout << command->execute(facade) << "\n";
            }
        }
        catch (const std::exception& ex) {
            std::cout << "[ERROR] " << ex.what() << "\n";
        }
    }

    return 0;
}