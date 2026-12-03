#pragma once

#include "Command.h"

#include <optional>
#include <string>
#include <vector>

using Tokens = std::vector<std::string>;

Tokens tokenize(const std::string& input);

class CommandHandler {
private:
    const CommandHandler* next_;

protected:
    virtual std::optional<Command> makeCommand(const Tokens& tokens) const = 0;

public:
    explicit CommandHandler(const CommandHandler* next = nullptr)
        : next_(next) {
    }

    virtual ~CommandHandler() = default;

    std::optional<Command> handle(const Tokens& tokens) const;
};

class ProductCommandHandler : public CommandHandler {
protected:
    std::optional<Command> makeCommand(const Tokens& tokens) const override;

public:
    using CommandHandler::CommandHandler;
};

class OrderCommandHandler : public CommandHandler {
protected:
    std::optional<Command> makeCommand(const Tokens& tokens) const override;

public:
    using CommandHandler::CommandHandler;
};

class InformationCommandHandler : public CommandHandler {
protected:
    std::optional<Command> makeCommand(const Tokens& tokens) const override;

public:
    using CommandHandler::CommandHandler;
};