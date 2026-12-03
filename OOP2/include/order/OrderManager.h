#pragma once

#include "Order.h"
#include "observer/IObserver.h"
#include <common/Attributes.h>
#include <vector>
#include <memory>
#include <string>

class OrderManager : public IObserver {
private:
    std::vector<std::unique_ptr<Order>> orders_;
    std::vector<std::string> customers_;
    Price turnover_{ 0 };
    int maxActiveOrders_ = 5;

public:
    explicit OrderManager(int maxActiveOrders = 5);

    Order* createOrder(const std::string& customer, const std::string& region);
    Order* registerOrder(std::unique_ptr<Order> order);
    Order* findOrder(int orderId) const;
    std::vector<const Order*> getOrders() const;
    void updateStatus(int orderId, OrderStatus newStatus);

    int getActiveOrdersCountForCustomer(const std::string& customer) const;
    int getTotalActiveOrdersCount() const;
    Price getTurnover() const { return turnover_; }
    size_t getCustomerCount() const { return customers_.size(); }

    void onOrderEvent(const OrderEvent& event) override;

    OrderManager(const OrderManager&) = delete;
    OrderManager& operator=(const OrderManager&) = delete;
};
