#include "order/Order.h"
#include "order/OrderEvent.h"
#include <algorithm>
#include <stdexcept>
#include <limits>

int Order::nextId_ = 1;

Order::Order(const std::string& customer, const std::string& region, OrderStatus status)
    : id_(nextId_++), customer_(customer), status_(status), region_(region) {
    if (customer_.empty()) {
        throw std::invalid_argument("Order: имя клиента не может быть пустым");
    }
}

void Order::ensureEditable() const {
    if (status_ != OrderStatus::Pending) {
        throw std::logic_error("Нельзя изменять состав, акции или доставку заказа после смены статуса с Pending");
    }
}

bool Order::isValidTransition(OrderStatus from, OrderStatus to) const {
    if (from == OrderStatus::Pending) {
        return to == OrderStatus::Paid || to == OrderStatus::Cancelled;
    }
    if (from == OrderStatus::Paid) {
        return to == OrderStatus::Shipped || to == OrderStatus::Cancelled;
    }
    if (from == OrderStatus::Shipped) {
        return to == OrderStatus::Delivered; // после отправки отменить нельзя
    }
    return false; // из Delivered и Cancelled переходов нет
}

void Order::addItem(const Product& product, Quantity qty) {
    ensureEditable();
    if (qty.getValue() <= 0) {
        throw std::invalid_argument("Order::addItem: количество должно быть положительным");
    }
    // Если товар уже есть (и не подарок) — увеличиваем количество
    for (auto& item : items_) {
        if (!item.isGift && item.productId == product.getId()) {
            item.quantity.change(qty.getValue());
            recalculateDiscounts();
            return;
        }
    }
    items_.emplace_back(product, qty, false);
    recalculateDiscounts();
}

void Order::addGiftItem(const Product& product, Quantity qty) {
    items_.emplace_back(product, qty, true);
}

void Order::removeItemByProductId(int productId) {
    ensureEditable();
    auto it = std::remove_if(items_.begin(), items_.end(), [productId](const OrderItem& item) {
        return !item.isGift && item.productId == productId;
        });
    if (it == items_.end()) {
        throw std::invalid_argument("Order::removeItem: товар не найден в заказе");
    }
    items_.erase(it, items_.end());
    recalculateDiscounts();
}

const std::vector<OrderItem>& Order::getItems() const {
    return items_;
}

Weight Order::getTotalWeight() const {
    double totalKg = 0.0;
    for (const auto& item : items_) {
        totalKg += item.getLineWeight().getValue();
    }
    return Weight(totalKg);
}

Price Order::getItemsSubtotal() const {
    long long totalCents = 0;

    for (const auto& item : items_) {
        if (!item.isGift) {
            totalCents += item.getLinePrice().getValue();

            if (totalCents > std::numeric_limits<int>::max()) {
                throw std::overflow_error("Сумма товаров превышает допустимый диапазон");
            }
        }
    }

    return Price(static_cast<int>(totalCents));
}

Price Order::getDiscountedItemsPrice() const {
    int afterDiscount = getItemsSubtotal().getValue() - totalDiscount_.getValue();
    return Price(afterDiscount > 0 ? afterDiscount : 0);
}

Price Order::getTotalPrice() const {
    if (paidTotal_.has_value()) {
        return *paidTotal_;
    }
    const int itemsPart = getDiscountedItemsPrice().getValue();
    int deliveryPart = 0;

    if (delivery_ != nullptr && !isDeliveryFree_) {
        deliveryPart = delivery_->getCost(*this).getValue();
    }

    const long long totalCents = static_cast<long long>(itemsPart) + deliveryPart;
    if (totalCents > std::numeric_limits<int>::max()) {
        throw std::overflow_error("Итоговая сумма заказа превышает допустимый диапазон");
    }

    return Price(static_cast<int>(totalCents));
}

void Order::setDelivery(std::shared_ptr<Delivery> newDelivery) {
    ensureEditable();
    if (!newDelivery) {
        throw std::invalid_argument("Order::setDelivery: доставка не может быть nullptr");
    }
    delivery_ = std::move(newDelivery);
}

void Order::applyDiscount(std::shared_ptr<Discount> discount) {
    ensureEditable();
    if (!discount) {
        throw std::invalid_argument("Order::applyDiscount: акция не может быть nullptr");
    }
    discounts_.push_back(std::move(discount));
    recalculateDiscounts();
}

void Order::recalculateDiscounts() {
    // Сбрасываем прошлые эффекты акций для строгой идемпотентности
    totalDiscount_ = Price(0);
    bonusBalance_ = Price(0);
    isDeliveryFree_ = false;
    items_.erase(
        std::remove_if(items_.begin(), items_.end(), [](const OrderItem& i) { return i.isGift; }),
        items_.end()
    );

    // Применяем все прикреплённые стратегии акций заново
    for (const auto& disc : discounts_) {
        disc->apply(*this);
    }
}

void Order::addDiscountAmount(Price amount) {
    if (amount.getValue() < 0) {
        throw std::invalid_argument("Order::addDiscountAmount: скидка не может быть отрицательной");
    }
    totalDiscount_.setValue(totalDiscount_.getValue() + amount.getValue());
}

void Order::addBonusBalanceAmount(Price amount) {
    if (amount.getValue() < 0) {
        throw std::invalid_argument("Order::addBonusBalanceAmount: бонус не может быть отрицательным");
    }
    bonusBalance_.setValue(bonusBalance_.getValue() + amount.getValue());
}

void Order::setFreeDelivery(bool free) {
    isDeliveryFree_ = free;
}

void Order::setStatus(OrderStatus newStatus) {
    // Защита от повторной установки того же статуса (не триггерим уведомления)
    if (newStatus == status_) {
        return;
    }
    if (!isValidTransition(status_, newStatus)) {
        throw std::logic_error("Недопустимый переход статуса заказа из " +
            statusToString(status_) + " в " + statusToString(newStatus));
    }
    const OrderStatus oldStatus = status_;
    const Price snapshotTotal = getTotalPrice();
    OrderEvent event(id_, oldStatus, newStatus, snapshotTotal);

    if (newStatus == OrderStatus::Paid) {
        paidTotal_ = snapshotTotal;
    }

    status_ = newStatus;
    notify(event);
}

void Order::setRegion(const std::string& newRegion) {
    ensureEditable();
    region_ = newRegion;
}

Order& operator+(Order& order, const std::shared_ptr<Discount>& discount) {
    order.applyDiscount(discount);
    return order;
}

std::ostream& operator<<(std::ostream& os, const Order& order) {
    os << "Заказ #" << order.getId()
        << " | Клиент: " << order.getCustomer()
        << " | Статус: " << statusToString(order.getStatus())
        << " | Итого: " << (order.getTotalPrice().getValue() / 100.0) << " руб."
        << " | Бонусы: " << (order.getBonusBalance().getValue() / 100.0) << " руб."
        << " | Вес: " << order.getTotalWeight().getValue() << " кг"
        << " | Регион: " << order.getRegion();
    return os;
}
