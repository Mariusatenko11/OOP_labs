#include "delivery/PickupDelivery.h"


Price PickupDelivery::getCost(const Order&) const {
    return Price(0); // 0 копеек
}

std::string PickupDelivery::getEstimatedTime() const {
    return "1-3 дня";
}

bool PickupDelivery::isAvailable(const Order&) const {
    return true; // без ограничений по массе
}
