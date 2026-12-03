#pragma once

#include "ShopMediator.h"

#include <iosfwd>
#include <string>
#include <vector>

enum class DeliveryMethod {
    Courier,
    Post,
    Pickup
};

enum class PromotionType {
    None,
    Percent,
    Cashback,
    FreeDelivery,
    Gift
};

struct Promotion {
    PromotionType type;
    double percent = 0.0;
};

class ShopFacade {
private:
    ShopMediator& mediator_;
    std::ostream& out_;
    std::string deliveryRegion_;

    void printOrder(const Order& order) const;

public:
    ShopFacade(ShopMediator& mediator, std::ostream& out,
        const std::string& deliveryRegion);

    void addProduct(int warehouseId, const std::string& type,
        const std::string& name, Price price,
        Quantity quantity, Weight weight);
    void changePrice(int warehouseId, int productId, Price price);
    void changeQuantity(int warehouseId, int productId, int delta);
    void moveProduct(int fromWarehouse, int toWarehouse, int productId);
    void removeProduct(int warehouseId, int productId);

    void createOrder(const std::string& customer, const std::string& region,
        const std::vector<OrderRequestItem>& items,
        DeliveryMethod delivery, Promotion promotion);
    void confirmPayment(int orderId);
    void cancelOrder(int orderId);
    void shipOrder(int orderId);
    void deliverOrder(int orderId);

    void showProducts(int warehouseId) const;
    void showOrders() const;
    void showStatistics() const;
    void showSettings() const;
    void showHelp() const;
};