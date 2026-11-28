#include "discount/CashbackDiscount.h"
#include "order/Order.h"
#include <cmath>
#include <stdexcept>

CashbackDiscount::CashbackDiscount(double percent) : percent_(percent) {
    if (percent_ < 0.0 || percent_ > 100.0) {
        throw std::invalid_argument("Процент кешбэка должен быть от 0 до 100");
    }
}

void CashbackDiscount::apply(Order& order) const {
    int discountedItemsCents = order.getDiscountedItemsPrice().getValue();
    int bonusCents = static_cast<int>(std::llround(discountedItemsCents * (percent_ / 100.0)));
    order.addBonusBalanceAmount(Price(bonusCents));
}
