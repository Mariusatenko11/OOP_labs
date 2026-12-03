#include "ShopMediator.h"

#include <common/Product.h>
#include <common/Warehouse.h>
#include <limits>
#include <unordered_map>
#include "order/OrderManager.h"

#include <stdexcept>
#include <utility>

namespace {
    Warehouse& selectWarehouse(int warehouseId, Warehouse& mainWarehouse,
        Warehouse& secondWarehouse) {
        if (warehouseId == 1) {
            return mainWarehouse;
        }
        if (warehouseId == 2) {
            return secondWarehouse;
        }

        throw std::invalid_argument("Warehouse not found: " +
            std::to_string(warehouseId));
    }
}

ShopMediator::ShopMediator(Warehouse& mainWarehouse, Warehouse& secondWarehouse,
    OrderManager& orderManager): mainWarehouse_(mainWarehouse), secondWarehouse_(secondWarehouse),orderManager_(orderManager) {
}

const Warehouse& ShopMediator::getWarehouse(int warehouseId) const {
    return selectWarehouse(warehouseId, mainWarehouse_, secondWarehouse_);
}

const OrderManager& ShopMediator::getOrderManager() const {
    return orderManager_;
}
int ShopMediator::getReservedQuantity(int productId) const {
    long long reserved = 0;

    for (const Order* order : orderManager_.getOrders()) {
        const OrderStatus status = order->getStatus();
        if (status != OrderStatus::Pending && status != OrderStatus::Paid) {
            continue;
        }

        for (const auto& item : order->getItems()) {
            if (!item.isGift && item.productId == productId) {
                reserved += item.quantity.getValue();
                if (reserved > std::numeric_limits<int>::max()) {
                    throw std::overflow_error("Reserved quantity exceeds the maximum");
                }
            }
        }
    }

    return static_cast<int>(reserved);
}

int ShopMediator::addProduct(int warehouseId, std::unique_ptr<Product> product) {
    Warehouse& warehouse = selectWarehouse(warehouseId, mainWarehouse_,
        secondWarehouse_);

    if (!product) {
        throw std::invalid_argument("Product is required");
    }

    const int productId = product->getId();
    if (mainWarehouse_.findById(productId) ||
        secondWarehouse_.findById(productId)) {
        throw std::invalid_argument("Product ID already exists: " +
            std::to_string(productId));
    }

    warehouse.addProduct(std::move(product));
    return productId;
}

void ShopMediator::changePrice(int warehouseId, int productId, Price price) {
    Product* product = getWarehouse(warehouseId).findById(productId);
    if (!product) {
        throw std::invalid_argument("Product not found: " +
            std::to_string(productId));
    }

    product->setPrice(price);
}
void ShopMediator::changeQuantity(int warehouseId, int productId, int delta) {
    Product* product = getWarehouse(warehouseId).findById(productId);
    if (!product) {
        throw std::invalid_argument("Product not found: " +
            std::to_string(productId));
    }

    const int currentQuantity = product->getQuantity().getValue();
    const long long newQuantity = static_cast<long long>(currentQuantity) + delta;

    if (newQuantity < getReservedQuantity(productId)) {
        throw std::logic_error("Stock cannot be reduced below the reserved quantity");
    }
    if (newQuantity > std::numeric_limits<int>::max()) {
        throw std::overflow_error("Stock exceeds the maximum quantity");
    }

    product->changeQuantity(delta);
}
void ShopMediator::moveProduct(int fromWarehouse, int toWarehouse,
    int productId) {
    Warehouse& source = selectWarehouse(fromWarehouse, mainWarehouse_,
        secondWarehouse_);
    Warehouse& target = selectWarehouse(toWarehouse, mainWarehouse_,
        secondWarehouse_);

    if (fromWarehouse == toWarehouse) {
        throw std::invalid_argument("Source and target warehouses must differ");
    }

    Product* product = source.findById(productId);
    if (!product) {
        throw std::invalid_argument("Product not found: " +
            std::to_string(productId));
    }
    if (getReservedQuantity(productId) > 0) {
        throw std::logic_error("Reserved product cannot be moved");
    }
    if (target.findById(productId)) {
        throw std::invalid_argument("Product already exists in the target warehouse");
    }

    product->transferTo(target);
    source.removeById(productId);
}

void ShopMediator::removeProduct(int warehouseId, int productId) {
    Warehouse& warehouse = selectWarehouse(warehouseId, mainWarehouse_,
        secondWarehouse_);

    if (!warehouse.findById(productId)) {
        throw std::invalid_argument("Product not found: " +
            std::to_string(productId));
    }
    if (getReservedQuantity(productId) > 0) {
        throw std::logic_error("Reserved product cannot be removed");
    }

    warehouse.removeById(productId);
}
const Order& ShopMediator::createOrder(
    const std::string& customer,
    const std::string& region,
    const std::vector<OrderRequestItem>& items,
    std::shared_ptr<Delivery> delivery,
    std::shared_ptr<Discount> discount) {

    if (items.empty()) {
        throw std::invalid_argument("Order must contain at least one item");
    }
    if (region.empty()) {
        throw std::invalid_argument("Delivery region is required");
    }

    auto order = std::make_unique<Order>(customer, region);
    std::unordered_map<int, int> requestedQuantities;

    for (const auto& item : items) {
        const int quantity = item.quantity.getValue();
        if (quantity <= 0) {
            throw std::invalid_argument("Order quantity must be positive");
        }

        const Product* product = mainWarehouse_.findById(item.productId);
        if (!product) {
            product = secondWarehouse_.findById(item.productId);
        }
        if (!product) {
            throw std::invalid_argument("Product not found: " +
                std::to_string(item.productId));
        }

        const int available = product->getQuantity().getValue()
            - getReservedQuantity(item.productId);
        int& alreadyRequested = requestedQuantities[item.productId];

        if (quantity > available - alreadyRequested) {
            throw std::logic_error("Not enough stock for product: " +
                std::to_string(item.productId));
        }

        alreadyRequested += quantity;
        order->addItem(*product, item.quantity);
    }

    order->setDelivery(std::move(delivery));
    if (discount) {
        order->applyDiscount(std::move(discount));
    }

    if (!order->getDelivery()->isAvailable(*order)) {
        throw std::logic_error("Delivery is unavailable for this order");
    }

    order->getTotalPrice();
    return *orderManager_.registerOrder(std::move(order));
}
void ShopMediator::confirmPayment(int orderId) {
    const Order* order = orderManager_.findOrder(orderId);
    if (!order) {
        throw std::invalid_argument("Order not found: " +
            std::to_string(orderId));
    }

    if (order->getStatus() == OrderStatus::Pending) {
        const auto delivery = order->getDelivery();
        if (!delivery || !delivery->isAvailable(*order)) {
            throw std::logic_error("Delivery is unavailable for this order");
        }

        const long long newTurnover =
            static_cast<long long>(orderManager_.getTurnover().getValue()) +
            order->getTotalPrice().getValue();

        if (newTurnover > std::numeric_limits<int>::max()) {
            throw std::overflow_error("Turnover exceeds the maximum amount");
        }
    }

    orderManager_.updateStatus(orderId, OrderStatus::Paid);
}

void ShopMediator::cancelOrder(int orderId) {
    orderManager_.updateStatus(orderId, OrderStatus::Cancelled);
}

void ShopMediator::shipOrder(int orderId) {
    const Order* order = orderManager_.findOrder(orderId);
    if (!order) {
        throw std::invalid_argument("Order not found: " +
            std::to_string(orderId));
    }
    if (order->getStatus() == OrderStatus::Shipped) {
        return;
    }
    if (order->getStatus() != OrderStatus::Paid) {
        throw std::logic_error("Only a paid order can be shipped");
    }

    const auto delivery = order->getDelivery();
    if (!delivery || !delivery->isAvailable(*order)) {
        throw std::logic_error("Delivery is unavailable for this order");
    }

    std::vector<std::pair<Product*, int>> shipment;

    for (const auto& item : order->getItems()) {
        if (item.isGift) {
            continue;
        }

        Product* product = mainWarehouse_.findById(item.productId);
        if (!product) {
            product = secondWarehouse_.findById(item.productId);
        }
        if (!product ||
            product->getQuantity().getValue() < getReservedQuantity(item.productId)) {
            throw std::logic_error("Stock reservation is invalid for product: " +
                std::to_string(item.productId));
        }

        shipment.emplace_back(product, item.quantity.getValue());
    }

    orderManager_.updateStatus(orderId, OrderStatus::Shipped);
    for (const auto& line : shipment) {
        line.first->changeQuantity(-line.second);
    }
}

void ShopMediator::deliverOrder(int orderId) {
    orderManager_.updateStatus(orderId, OrderStatus::Delivered);
}