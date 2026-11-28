#include "discount/GiftDiscount.h"
#include "order/Order.h"
#include <stdexcept>

GiftDiscount::GiftDiscount(std::unique_ptr<Product> giftProduct, Quantity qty)
    : giftPrototype_(std::move(giftProduct)), giftQuantity_(qty) {
    if (!giftPrototype_) {
        throw std::invalid_argument("GiftDiscount: товар-подарок не может быть nullptr");
    }
}

void GiftDiscount::apply(Order& order) const {
    // Добавляем бесплатную подарочную позицию через clone() товара из ЛР №1
    order.addGiftItem(*giftPrototype_, giftQuantity_);
}
