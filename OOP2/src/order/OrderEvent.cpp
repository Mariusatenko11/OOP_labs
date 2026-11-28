#include "order/OrderEvent.h"
#include <ctime>

OrderEvent::OrderEvent(int id, OrderStatus oldSt, OrderStatus newSt, Price total)
    : orderId_(id), oldStatus_(oldSt), newStatus_(newSt), orderTotal_(total) {
    std::time_t now = std::time(nullptr);
    char buf[32];
    std::tm tmBuf{};
#ifdef _WIN32
    localtime_s(&tmBuf, &now);
#else
    localtime_r(&now, &tmBuf);
#endif
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tmBuf);
    timestamp_ = buf;
}

int OrderEvent::getId() const { return orderId_; }
OrderStatus OrderEvent::getOldStatus() const { return oldStatus_; }
OrderStatus OrderEvent::getNewStatus() const { return newStatus_; }
Price OrderEvent::getOrderTotal() const { return orderTotal_; }
const std::string& OrderEvent::getTimeStamp() const { return timestamp_; }
