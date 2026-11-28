#pragma once
#include "Discount.h"

class PercentDiscount : public Discount {
private:
    double percent_; // например, 10.0 для 10%
public:
    explicit PercentDiscount(double percent = 10.0);
    void apply(Order& order) const override;
};
