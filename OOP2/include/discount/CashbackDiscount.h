#pragma once
#include "Discount.h"

class CashbackDiscount : public Discount {
private:
    double percent_;
public:
    explicit CashbackDiscount(double percent = 5.0);
    void apply(Order& order) const override;
};
