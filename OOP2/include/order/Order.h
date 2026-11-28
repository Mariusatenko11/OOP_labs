#pragma once

#include "OrderItem.h"
#include "OrderStatus.h"
#include "observer/IObservable.h"
#include "delivery/Delivery.h"
#include "discount/Discount.h"
#include <common/Product.h>
#include <common/Attributes.h>
#include <string>
#include <vector>
#include <memory>
#include <ostream>

class Order : public IObservable {
private:
    int id_;
    static int nextId_;
    std::string customer_;
    std::vector<OrderItem> items_;
    OrderStatus status_;
    std::shared_ptr<Delivery> delivery_;
    std::vector<std::shared_ptr<Discount>> discounts_;

    Price totalDiscount_{ 0 };
    Price bonusBalance_{ 0 };
    bool isDeliveryFree_ = false;
    std::string region_;

    void ensureEditable() const;
    bool isValidTransition(OrderStatus from, OrderStatus to) const;

public:
    Order(const std::string& customer, const std::string& region, OrderStatus status = OrderStatus::Pending);

    // Работа с позициями заказа (используем Product из common)
    void addItem(const Product& product, Quantity qty = Quantity(1));
    void addGiftItem(const Product& product, Quantity qty = Quantity(1));
    void removeItemByProductId(int productId);
    const std::vector<OrderItem>& getItems() const;

    // Расчёты с использованием Price и Weight из common
    Weight getTotalWeight() const;
    Price getItemsSubtotal() const;        // сумма товаров до скидки
    Price getDiscountedItemsPrice() const; // сумма товаров после ценовой скидки (для Cashback)
    Price getTotalPrice() const;           // итоговая сумма к оплате (товары - скидка + доставка)
    Price getTotalDiscount() const { return totalDiscount_; }
    Price getBonusBalance() const { return bonusBalance_; }

    // Доставка и акции (идемпотентный пересчёт)
    void setDelivery(std::shared_ptr<Delivery> newDelivery);
    std::shared_ptr<Delivery> getDelivery() const { return delivery_; }
    void applyDiscount(std::shared_ptr<Discount> discount);
    void recalculateDiscounts();

    void addDiscountAmount(Price amount);
    void addBonusBalanceAmount(Price amount);
    void setFreeDelivery(bool free = true);

    // Статусы (конечный автомат) и метаданные
    void setStatus(OrderStatus newStatus);
    OrderStatus getStatus() const { return status_; }
    int getId() const { return id_; }
    const std::string& getCustomer() const { return customer_; }
    const std::string& getRegion() const { return region_; }
    void setRegion(const std::string& newRegion);

    Order(const Order&) = delete;
    Order& operator=(const Order&) = delete;
    Order(Order&&) = delete;
    Order& operator=(Order&&) = delete;
};

// Перегрузка операторов (Этап 3, п. 11)
Order& operator+(Order& order, const std::shared_ptr<Discount>& discount);
std::ostream& operator<<(std::ostream& os, const Order& order);
