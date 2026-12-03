#include "order/OrderManager.h"
#include "order/OrderEvent.h"
#include <iostream>
#include <algorithm>
#include <stdexcept>

OrderManager::OrderManager(int maxActiveOrders) : maxActiveOrders_(maxActiveOrders) {}

int OrderManager::getActiveOrdersCountForCustomer(const std::string& customer) const {
    int count = 0;
    for (const auto& order : orders_) {
        if (order->getCustomer() == customer &&
            order->getStatus() != OrderStatus::Delivered &&
            order->getStatus() != OrderStatus::Cancelled) {
            count++;
        }
    }
    return count;
}

int OrderManager::getTotalActiveOrdersCount() const {
    int count = 0;
    for (const auto& order : orders_) {
        if (order->getStatus() != OrderStatus::Delivered &&
            order->getStatus() != OrderStatus::Cancelled) {
            count++;
        }
    }
    return count;
}

Order* OrderManager::createOrder(const std::string& customer, const std::string& region) {
    if (getActiveOrdersCountForCustomer(customer) >= maxActiveOrders_) {
        throw std::runtime_error("Превышен лимит активных заказов (" +
            std::to_string(maxActiveOrders_) + ") для клиента " + customer);
    }

    auto order = std::make_unique<Order>(customer, region, OrderStatus::Pending);
    order->subscribe(this);
    Order* rawPtr = order.get();
    orders_.push_back(std::move(order));

    if (std::find(customers_.begin(), customers_.end(), customer) == customers_.end()) {
        customers_.push_back(customer);
    }

    return rawPtr;
}

Order* OrderManager::findOrder(int orderId) const {
    for (const auto& order : orders_) {
        if (order->getId() == orderId) {
            return order.get();
        }
    }
    return nullptr;
}

void OrderManager::updateStatus(int orderId, OrderStatus newStatus) {
    Order* order = findOrder(orderId);
    if (!order) {
        throw std::invalid_argument("OrderManager: заказ #" + std::to_string(orderId) + " не найден");
    }
    order->setStatus(newStatus);
}
std::vector<const Order*> OrderManager::getOrders() const {
    std::vector<const Order*> result;
    result.reserve(orders_.size());

    for (const auto& order : orders_) {
        result.push_back(order.get());
    }

    return result;
}
Order* OrderManager::registerOrder(std::unique_ptr<Order> order) {
    if (!order || order->getStatus() != OrderStatus::Pending) {
        throw std::invalid_argument("Для регистрации нужен заказ в статусе Pending");
    }

    const std::string& customer = order->getCustomer();
    if (getActiveOrdersCountForCustomer(customer) >= maxActiveOrders_) {
        throw std::runtime_error("Превышен лимит активных заказов для клиента " +
            customer);
    }

    const bool isNewCustomer =
        std::find(customers_.begin(), customers_.end(), customer) == customers_.end();

    order->subscribe(this);
    Order* registeredOrder = order.get();
    orders_.push_back(std::move(order));

    if (isNewCustomer) {
        try {
            customers_.push_back(customer);
        }
        catch (...) {
            orders_.pop_back();
            throw;
        }
    }

    return registeredOrder;
}
void OrderManager::onOrderEvent(const OrderEvent& event) {
    if (event.getNewStatus() == OrderStatus::Paid) {
        turnover_.setValue(turnover_.getValue() + event.getOrderTotal().getValue());
        std::cout << "[OrderManager] Заказ #" << event.getId() << " оплачен (+"
            << (event.getOrderTotal().getValue() / 100.0) << " руб.). Оборот: "
            << (turnover_.getValue() / 100.0) << " руб.\n";
    }
    else if (event.getNewStatus() == OrderStatus::Cancelled) {
        // Если отменили уже ОПЛАЧЕННЫЙ заказ — корректируем оборот (возврат)
        if (event.getOldStatus() == OrderStatus::Paid) {
            int newTurnover = turnover_.getValue() - event.getOrderTotal().getValue();
            turnover_.setValue(newTurnover > 0 ? newTurnover : 0);
            std::cout << "[OrderManager] Возврат по отменённому оплаченному заказу #" << event.getId()
                << " (-" << (event.getOrderTotal().getValue() / 100.0) << " руб.). Оборот: "
                << (turnover_.getValue() / 100.0) << " руб.\n";
        }
        else {
            std::cout << "[OrderManager] Неоплаченный заказ #" << event.getId()
                << " отменён. Лимит клиента освобождён.\n";
        }
    }
    else if (event.getNewStatus() == OrderStatus::Delivered) {
        std::cout << "[OrderManager] Заказ #" << event.getId() << " успешно доставлен.\n";
    }
}
