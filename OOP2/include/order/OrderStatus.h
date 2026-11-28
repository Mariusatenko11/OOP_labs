#pragma once
#include <string>

enum class OrderStatus {
    Pending,
    Paid,
    Shipped,
    Delivered,
    Cancelled
};

inline std::string statusToString(OrderStatus status) {
    switch (status) {
    case OrderStatus::Pending:   return "Ожидает оплаты (Pending)";
    case OrderStatus::Paid:      return "Оплачен (Paid)";
    case OrderStatus::Shipped:   return "Отправлен (Shipped)";
    case OrderStatus::Delivered: return "Доставлен (Delivered)";
    case OrderStatus::Cancelled: return "Отменён (Cancelled)";
    }
    return "Неизвестно";
}
