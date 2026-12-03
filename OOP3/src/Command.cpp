#include "Command.h"

#include <utility>

Command::Command(std::function<void(ShopFacade&)> action)
    : action_(std::move(action)) {
}

void Command::execute(ShopFacade& shop) const {
    action_(shop);
}