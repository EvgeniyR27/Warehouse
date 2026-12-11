#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Command.h"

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

// 1. Обработчик команд настройки логирования (set_logger / set_format)
class LoggingCommandHandler : public BaseCommandHandler {
public:
    std::unique_ptr<ICommand> handle(const std::vector<std::string>& tokens) override;
};

// 2. Обработчик товарных и складских команд
class ProductCommandHandler : public BaseCommandHandler {
private:
    int autoProductIdCounter_ = 200;

public:
    std::unique_ptr<ICommand> handle(const std::vector<std::string>& tokens) override;
};

// 3. Обработчик команд жизненного цикла заказа
class OrderCommandHandler : public BaseCommandHandler {
public:
    std::unique_ptr<ICommand> handle(const std::vector<std::string>& tokens) override;
};

// 4. Обработчик информационных команд (show / status / help)
class QueryCommandHandler : public BaseCommandHandler {
public:
    std::unique_ptr<ICommand> handle(const std::vector<std::string>& tokens) override;
};

class CommandParserChain {
private:
    std::shared_ptr<ICommandHandler> head_;

public:
    CommandParserChain();

    static std::vector<std::string> tokenize(const std::string& input);
    std::unique_ptr<ICommand> parse(const std::string& input) const;
};