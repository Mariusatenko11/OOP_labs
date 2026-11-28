#include "discount/FreeDeliveryDiscount.h"
#include "order/Order.h"

void FreeDeliveryDiscount::apply(Order& order) const {
    // Обнуляет только компонент доставки
    order.setFreeDelivery(true);
}
