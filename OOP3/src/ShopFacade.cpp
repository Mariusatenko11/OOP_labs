#include "ShopFacade.h"

#include <common/Product.h>
#include <common/Warehouse.h>
#include "delivery/CourierDelivery.h"
#include "delivery/DeliveryProxy.h"
#include "delivery/PickupDelivery.h"
#include "delivery/PostDelivery.h"
#include "discount/CashbackDiscount.h"
#include "discount/FreeDeliveryDiscount.h"
#include "discount/GiftDiscount.h"
#include "discount/PercentDiscount.h"
#include "order/OrderManager.h"

#include <cmath>
#include <memory>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace {

    std::unique_ptr<ProductFactory> selectFactory(const std::string& type) {
        if (type == "Smartphone") return std::make_unique<SmartphoneFactory>();
        if (type == "Laptop") return std::make_unique<LaptopFactory>();
        if (type == "TSirt") return std::make_unique<TSirtFactory>();
        if (type == "Jacket") return std::make_unique<JacketFactory>();
        if (type == "Milk") return std::make_unique<MilkFactory>();
        if (type == "Bread") return std::make_unique<BreadFactory>();

        throw std::invalid_argument("Unknown product type: " + type);
    }

    std::shared_ptr<Delivery> selectDelivery(DeliveryMethod method) {
        switch (method) {
        case DeliveryMethod::Courier:
            return std::make_shared<CourierDelivery>();
        case DeliveryMethod::Post:
            return std::make_shared<PostDelivery>();
        case DeliveryMethod::Pickup:
            return std::make_shared<PickupDelivery>();
        }

        throw std::invalid_argument("Unknown delivery method");
    }

    std::shared_ptr<Discount> selectPromotion(Promotion promotion) {
        if ((promotion.type == PromotionType::Percent ||
            promotion.type == PromotionType::Cashback) &&
            (!std::isfinite(promotion.percent) ||
                promotion.percent < 0.0 || promotion.percent > 100.0)) {
            throw std::invalid_argument("Promotion percent must be between 0 and 100");
        }

        switch (promotion.type) {
        case PromotionType::None:
            return nullptr;
        case PromotionType::Percent:
            return std::make_shared<PercentDiscount>(promotion.percent);
        case PromotionType::Cashback:
            return std::make_shared<CashbackDiscount>(promotion.percent);
        case PromotionType::FreeDelivery:
            return std::make_shared<FreeDeliveryDiscount>();
        case PromotionType::Gift: {
            TSirtFactory factory;
            auto gift = factory.createProduct(
                0, "Gift T-shirt", Price(0), Quantity(1), Weight(0.2));
            return std::make_shared<GiftDiscount>(std::move(gift));
        }
        }

        throw std::invalid_argument("Unknown promotion");
    }

    std::string formatPrice(Price price) {
        const int value = price.getValue();
        const int cents = value % 100;

        return std::to_string(value / 100) + "." +
            (cents < 10 ? "0" : "") + std::to_string(cents) + " RUB";
    }

} // namespace

ShopFacade::ShopFacade(ShopMediator& mediator, std::ostream& out,
    const std::string& deliveryRegion)
    : mediator_(mediator), out_(out), deliveryRegion_(deliveryRegion) {
}

void ShopFacade::addProduct(int warehouseId, const std::string& type,
    const std::string& name, Price price,
    Quantity quantity, Weight weight) {
    if (name.empty()) {
        throw std::invalid_argument("Product name is required");
    }

    auto factory = selectFactory(type);
    auto product = factory->createProduct(0, name, price, quantity, weight);
    const int id = mediator_.addProduct(warehouseId, std::move(product));

    out_ << "Product #" << id << " added to warehouse #" << warehouseId << '\n';
}

void ShopFacade::changePrice(int warehouseId, int productId, Price price) {
    mediator_.changePrice(warehouseId, productId, price);
    out_ << "Product #" << productId << " price: " << formatPrice(price) << '\n';
}

void ShopFacade::changeQuantity(int warehouseId, int productId, int delta) {
    mediator_.changeQuantity(warehouseId, productId, delta);
    out_ << "Product #" << productId << " quantity updated\n";
}

void ShopFacade::moveProduct(int fromWarehouse, int toWarehouse, int productId) {
    mediator_.moveProduct(fromWarehouse, toWarehouse, productId);
    out_ << "Product #" << productId << " moved to warehouse #" << toWarehouse << '\n';
}

void ShopFacade::removeProduct(int warehouseId, int productId) {
    mediator_.removeProduct(warehouseId, productId);
    out_ << "Product #" << productId << " removed\n";
}

void ShopFacade::createOrder(const std::string& customer, const std::string& region,
    const std::vector<OrderRequestItem>& items,
    DeliveryMethod delivery, Promotion promotion) {
    auto proxy = std::make_shared<DeliveryProxy>(
        selectDelivery(delivery), deliveryRegion_);

    const Order& order = mediator_.createOrder(
        customer, region, items, proxy, selectPromotion(promotion));

    printOrder(order);
}

void ShopFacade::confirmPayment(int orderId) {
    mediator_.confirmPayment(orderId);
    out_ << "Payment confirmed for order #" << orderId << '\n';
}

void ShopFacade::cancelOrder(int orderId) {
    mediator_.cancelOrder(orderId);
    out_ << "Order #" << orderId << " cancelled\n";
}

void ShopFacade::shipOrder(int orderId) {
    mediator_.shipOrder(orderId);
    out_ << "Order #" << orderId << " shipped\n";
}

void ShopFacade::deliverOrder(int orderId) {
    mediator_.deliverOrder(orderId);
    out_ << "Order #" << orderId << " delivered\n";
}

void ShopFacade::showProducts(int warehouseId) const {
    const Warehouse& warehouse = mediator_.getWarehouse(warehouseId);
    out_ << "Warehouse #" << warehouseId << '\n';

    for (const auto& product : warehouse) {
        const int physical = product->getQuantity().getValue();
        const int reserved = mediator_.getReservedQuantity(product->getId());

        out_ << '#' << product->getId() << " | " << product->getName()
            << " | " << product->getCategory()
            << " | " << formatPrice(product->getPrice())
            << " | " << product->getWeight().getValue() << " kg per unit"
            << " | stock: " << physical
            << " | reserved: " << reserved
            << " | available: " << physical - reserved << '\n';
    }
}

void ShopFacade::printOrder(const Order& order) const {
    const Price total = order.getTotalPrice();
    const auto delivery = order.getDelivery();

    out_ << "Order #" << order.getId() << " | " << statusToString(order.getStatus())
        << " | customer: " << order.getCustomer()
        << " | region: " << order.getRegion()
        << " | delivery: " << (delivery ? delivery->getName() : "-")
        << " | total: " << formatPrice(total)
        << " | cashback: " << formatPrice(order.getBonusBalance())
        << " | weight: " << order.getTotalWeight().getValue() << " kg\n";

    for (const auto& item : order.getItems()) {
        out_ << "  #" << item.productId << ' ' << item.productName
            << " x " << item.quantity.getValue()
            << " | " << formatPrice(item.unitPriceSnapshot) << " per unit";

        if (item.isGift) {
            out_ << " | gift";
        }

        out_ << '\n';
    }
}

void ShopFacade::showOrders() const {
    const auto orders = mediator_.getOrderManager().getOrders();

    if (orders.empty()) {
        out_ << "No orders yet\n";
    }

    for (const Order* order : orders) {
        printOrder(*order);
    }
}

void ShopFacade::showStatistics() const {
    const OrderManager& manager = mediator_.getOrderManager();

    out_ << "Orders: " << manager.getOrders().size()
        << " | active: " << manager.getTotalActiveOrdersCount()
        << " | customers: " << manager.getCustomerCount()
        << " | turnover after refunds: " << formatPrice(manager.getTurnover())
        << '\n';
}

void ShopFacade::showSettings() const {
    out_ << "Warehouses: 1 (main), 2 (secondary)\n"
        << "Delivery region: " << deliveryRegion_ << '\n'
        << "Delivery methods: courier, post, pickup\n"
        << "Promotions: none, percent:VALUE, cashback:VALUE, free-delivery, gift\n";
}

void ShopFacade::showHelp() const {
    out_ << R"(add product WAREHOUSE TYPE "NAME" PRICE QUANTITY WEIGHT
change price WAREHOUSE PRODUCT_ID PRICE
change quantity WAREHOUSE PRODUCT_ID DELTA
move product FROM_WAREHOUSE TO_WAREHOUSE PRODUCT_ID
remove product WAREHOUSE PRODUCT_ID
show products WAREHOUSE
create order "CUSTOMER" "REGION" DELIVERY PROMOTION ID:QUANTITY [ID:QUANTITY ...]
confirm payment ORDER_ID
cancel order ORDER_ID
ship order ORDER_ID
deliver order ORDER_ID
show orders
show statistics
show settings
help
exit

Product types: Smartphone, Laptop, TSirt, Jacket, Milk, Bread.
Enter prices in rubles, weight in kilograms, and quantity changes as signed integers.
Use quotes for names and regions containing spaces.
)";
}