#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Command.h"

// Базовый узел Цепочки обязанностей (Chain of Responsibility)
class ICommandHandler {
public:
    virtual ~ICommandHandler() = default;
    virtual void setNext(std::shared_ptr<ICommandHandler> next) = 0;
    virtual std::unique_ptr<ICommand> handle(const std::vector<std::string>& tokens) = 0;
};

class BaseCommandHandler : public ICommandHandler {
private:
    std::shared_ptr<ICommandHandler> next_;

protected:
    std::unique_ptr<ICommand> passToNext(const std::vector<std::string>& tokens);

public:
    void setNext(std::shared_ptr<ICommandHandler> next) override;
};

// 1. Обработчик товарных и складских команд
class ProductCommandHandler : public BaseCommandHandler {
private:
    int autoProductIdCounter_ = 200;

public:
    std::unique_ptr<ICommand> handle(const std::vector<std::string>& tokens) override;
};

// 2. Обработчик команд жизненного цикла заказа
class OrderCommandHandler : public BaseCommandHandler {
public:
    std::unique_ptr<ICommand> handle(const std::vector<std::string>& tokens) override;
};

// 3. Обработчик информационных команд (show / help)
class QueryCommandHandler : public BaseCommandHandler {
public:
    std::unique_ptr<ICommand> handle(const std::vector<std::string>& tokens) override;
};

// Единый парсер-диспетчер: разбивает строку на токены (с поддержкой кавычек) и запускает цепочку
class CommandParserChain {
private:
    std::shared_ptr<ICommandHandler> head_;

public:
    CommandParserChain();

    static std::vector<std::string> tokenize(const std::string& input);
    std::unique_ptr<ICommand> parse(const std::string& input) const;
};