#pragma once

#include "Command.h"
#include <memory>
#include <string>
#include <vector>

class CommandHandler {
public:
    virtual ~CommandHandler() = default;

    void setNext(std::unique_ptr<CommandHandler> next);
    virtual std::unique_ptr<Command> handle(const std::vector<std::string>& tokens, size_t argIdx) = 0;

protected:
    std::unique_ptr<CommandHandler> next_;
};

class LoggingCommandHandler : public CommandHandler {
public:
    std::unique_ptr<Command> handle(const std::vector<std::string>& tokens, size_t argIdx) override;
};

class SaveShopHandler : public CommandHandler {
public:
    std::unique_ptr<Command> handle(const std::vector<std::string>& tokens, size_t argIdx) override;
};

class LoadShopHandler : public CommandHandler {
public:
    std::unique_ptr<Command> handle(const std::vector<std::string>& tokens, size_t argIdx) override;
};

class ProductCommandHandler : public CommandHandler {
public:
    std::unique_ptr<Command> handle(const std::vector<std::string>& tokens, size_t argIdx) override;
};

class OrderCommandHandler : public CommandHandler {
public:
    std::unique_ptr<Command> handle(const std::vector<std::string>& tokens, size_t argIdx) override;
};

class QueryCommandHandler : public CommandHandler {
public:
    std::unique_ptr<Command> handle(const std::vector<std::string>& tokens, size_t argIdx) override;
};

class CommandParserChain {
public:
    CommandParserChain();

    std::unique_ptr<Command> parse(const std::string& commandLine) const;
    static std::vector<std::string> tokenize(const std::string& line);

private:
    std::unique_ptr<CommandHandler> head_;
};