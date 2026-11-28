#pragma once
#include "Discount.h"
#include <common/Product.h>
#include <memory>

class GiftDiscount : public Discount {
private:
    std::unique_ptr<Product> giftPrototype_;
    Quantity giftQuantity_;
public:
    GiftDiscount(std::unique_ptr<Product> giftProduct, Quantity qty = Quantity(1));
    void apply(Order& order) const override;
};

