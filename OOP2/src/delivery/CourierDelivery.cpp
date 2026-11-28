#include "delivery/CourierDelivery.h"
#include "order/Order.h"
#include <stdexcept>

Price CourierDelivery::getCost(const Order& order) const {
    if (!isAvailable(order)) {
        throw std::invalid_argument("Курьерская доставка недоступна: превышен лимит веса (20 кг)");
    }
    return Price(50000); // 500 руб. = 50000 копеек
}

std::string CourierDelivery::getEstimatedTime() const {
    return "1-2 дня";
}

bool CourierDelivery::isAvailable(const Order& order) const {
    return order.getTotalWeight().getValue() <= 20.0;
}
