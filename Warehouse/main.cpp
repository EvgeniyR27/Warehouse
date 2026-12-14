#include "CommandChain.h"
#include "ShopFacade.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef NOGDI
#define NOGDI
#endif
#include <windows.h>
#ifdef ERROR
#undef ERROR
#endif
#endif

#include <clocale>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

    void runCommand(CommandParserChain& parser, ShopFacade& facade, const std::string& line) {
        std::cout << "\n> " << line << "\n";
        try {
            auto cmd = parser.parse(line);
            if (!cmd) {
                throw std::runtime_error("Неизвестная команда: " + line);
            }
            cmd->execute(facade);
        }
        catch (const std::exception& ex) {
            std::cout << "[ERROR] " << ex.what() << "\n";
        }
    }

    void corruptSaveFile(const std::string& filename) {
        std::fstream file(filename, std::ios::in | std::ios::out | std::ios::binary);
        if (!file.is_open()) {
            throw std::runtime_error("Не удалось открыть файл для симуляции повреждения: " + filename);
        }
        file.seekg(0, std::ios::end);
        std::streamoff size = file.tellg();
        if (size > 30) {
            file.seekp(size - 10, std::ios::beg);
            file.put('X');
            file.flush();
        }
    }

} // namespace

int main() {
#ifdef _WIN32
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
#endif
    std::setlocale(LC_ALL, "Russian");

    ShopFacade facade;
    CommandParserChain parser;

    std::cout << "=== ЛР №5: Сериализация состояния магазина (Memento + RAII + CRC32) ===\n";

    // Сценарий 1: Сохранение текущего состояния
    std::cout << "\n--- Сценарий 1: Сохранение текущего состояния ---\n";
    runCommand(parser, facade, "add product Smartphone \"iPhone 15\" 100000 5");
    runCommand(parser, facade, "create order \"Иван\" 1 courier");
    runCommand(parser, facade, "save shop1.sav");

    // Сценарий 2: Загрузка сохранённого состояния
    std::cout << "\n--- Сценарий 2: Загрузка сохранённого состояния ---\n";
    runCommand(parser, facade, "add product Laptop \"MacBook Air\" 150000 3");
    runCommand(parser, facade, "load shop1.sav");
    runCommand(parser, facade, "show products");
    runCommand(parser, facade, "show orders");

    // Сценарий 3: Загрузка повреждённого файла
    std::cout << "\n--- Сценарий 3: Загрузка повреждённого файла ---\n";
    corruptSaveFile("shop1.sav");
    runCommand(parser, facade, "load shop1.sav");
    runCommand(parser, facade, "show products");

    // Сценарий 4: Сохранение во время активной работы и продолжение без перезапуска
    std::cout << "\n--- Сценарий 4: Сохранение в середине работы и откат изменений ---\n";
    runCommand(parser, facade, "save mid.sav");
    runCommand(parser, facade, "change price 1 90000");
    runCommand(parser, facade, "show products");
    runCommand(parser, facade, "load mid.sav");
    runCommand(parser, facade, "show products");

    // Сценарий 5: Сохранение и восстановление активных скидок
    std::cout << "\n--- Сценарий 5: Сохранение и восстановление активных скидок ---\n";
    runCommand(parser, facade, "activate discount percent 10");
    runCommand(parser, facade, "save promo.sav");
    runCommand(parser, facade, "load mid.sav");
    runCommand(parser, facade, "load promo.sav");
    runCommand(parser, facade, "show statistics");

    // Интерактивный режим
    std::cout << "\n=== Интерактивный режим (команды: save <file>, load <file>, exit) ===\n";
    std::string input;
    while (true) {
        std::cout << "shop> ";
        if (!std::getline(std::cin, input) || input == "exit") {
            break;
        }
        if (input.empty()) {
            continue;
        }
        runCommand(parser, facade, input);
    }

    return 0;
}