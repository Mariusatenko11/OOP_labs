#include "discount/PercentDiscount.h"
#include "order/Order.h"
#include <cmath>
#include <stdexcept>

PercentDiscount::PercentDiscount(double percent) : percent_(percent) {
    if (percent_ < 0.0 || percent_ > 100.0) {
        throw std::invalid_argument("ѕроцент скидки должен быть от 0 до 100");
    }
}

void PercentDiscount::apply(Order& order) const {
    // —читаем скидку только от стоимости товаров (доставка не дешевеет автоматически)
    int itemsTotalCents = order.getItemsSubtotal().getValue();
    int discountCents = static_cast<int>(std::llround(itemsTotalCents * (percent_ / 100.0)));
    order.addDiscountAmount(Price(discountCents));
}
