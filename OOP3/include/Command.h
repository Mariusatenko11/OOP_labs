#pragma once

#include <functional>

class ShopFacade;

class Command {
private:
    std::function<void(ShopFacade&)> action_;

public:
    explicit Command(std::function<void(ShopFacade&)> action);

    void execute(ShopFacade& shop) const;
};