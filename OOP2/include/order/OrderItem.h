#pragma once

#include <common/Product.h>
#include <common/Attributes.h>
#include <string>
#include <limits>
#include <stdexcept>

struct OrderItem {
    int productId;
    std::string productName;
    Price unitPriceSnapshot; // снимок цены на момент добавления
    Quantity quantity;       // заказанное количество (остаток на складе не трогаем)
    Weight unitWeight;
    bool isGift = false;

    OrderItem(const Product& product, Quantity qty, bool gift = false)
        : productId(product.getId()),
        productName(product.getName()),
        unitPriceSnapshot(gift ? Price(0) : product.getPrice()),
        quantity(qty),
        unitWeight(product.getWeight()),
        isGift(gift) {
    }

    Price getLinePrice() const {
        const long long lineTotal =
            static_cast<long long>(unitPriceSnapshot.getValue()) * quantity.getValue();

        if (lineTotal > std::numeric_limits<int>::max()) {
            throw std::overflow_error("Стоимость строки заказа превышает допустимый диапазон");
        }

        return Price(static_cast<int>(lineTotal));
    }

    Weight getLineWeight() const {
        return Weight(unitWeight.getValue() * quantity.getValue());
    }
};
