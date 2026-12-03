#pragma once

#include <common/Attributes.h>
#include <memory>
#include <string>
#include <vector>

class Warehouse;
class Product;
class OrderManager;
class Order;
class Delivery;
class Discount;

struct OrderRequestItem {
    int productId;
    Quantity quantity;
};

class ShopMediator {
private:
    Warehouse& mainWarehouse_;
    Warehouse& secondWarehouse_;
    OrderManager& orderManager_;

public:
    ShopMediator(Warehouse& mainWarehouse, Warehouse& secondWarehouse,
        OrderManager& orderManager);

    const Warehouse& getWarehouse(int warehouseId) const;
    const OrderManager& getOrderManager() const;
    int getReservedQuantity(int productId) const;

    int addProduct(int warehouseId, std::unique_ptr<Product> product);
    void changePrice(int warehouseId, int productId, Price price);
    void changeQuantity(int warehouseId, int productId, int delta);
    void moveProduct(int fromWarehouse, int toWarehouse, int productId);
    void removeProduct(int warehouseId, int productId);

    const Order& createOrder(const std::string& customer,
        const std::string& region,
        const std::vector<OrderRequestItem>& items,
        std::shared_ptr<Delivery> delivery,
        std::shared_ptr<Discount> discount);

    void confirmPayment(int orderId);
    void cancelOrder(int orderId);
    void shipOrder(int orderId);
    void deliverOrder(int orderId);
};