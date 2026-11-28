#include "delivery/PostDelivery.h"
#include "order/Order.h"
#include <stdexcept>

Price PostDelivery::getCost(const Order& order) const {
    if (!isAvailable(order)) {
        throw std::invalid_argument("Доставка почтой недоступна: превышен лимит веса (10 кг)");
    }
    return Price(20000); // 200 руб. = 20000 копеек
}

std::string PostDelivery::getEstimatedTime() const {
    return "5-10 дней";
}

bool PostDelivery::isAvailable(const Order& order) const {
    return order.getTotalWeight().getValue() <= 10.0;
}
