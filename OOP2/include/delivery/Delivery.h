#pragma once
#include <string>
#include <common/Attributes.h>

class Order; 

class Delivery {
public:
    virtual ~Delivery() = default;

    virtual Price getCost(const Order& order) const = 0;
    virtual std::string getEstimatedTime() const = 0;
    virtual bool isAvailable(const Order& order) const = 0;
    virtual std::string getName() const = 0;
};
