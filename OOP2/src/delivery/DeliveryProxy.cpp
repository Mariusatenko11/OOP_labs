#include "delivery/DeliveryProxy.h"
#include "order/Order.h"
#include <stdexcept>
#include <iostream>
#include <cmath>

constexpr double MAX_PROXY_WEIGHT_KG = 1500.0;

DeliveryProxy::DeliveryProxy(std::shared_ptr<Delivery> delivery, std::string region, int tariffVersion)
    : availableRegion_(std::move(region)), tariffVersion_(tariffVersion) {
    if (!delivery) {
        throw std::invalid_argument("DeliveryProxy: реальная доставка не может быть nullptr");
    }
    realDelivery_ = std::move(delivery);
}

void DeliveryProxy::setDelivery(std::shared_ptr<Delivery> delivery) {
    if (!delivery) {
        throw std::invalid_argument("DeliveryProxy: реальная доставка не может быть nullptr");
    }
    realDelivery_ = std::move(delivery);
    hasCache_ = false; // инвалидируем кеш при смене стратегии
}

void DeliveryProxy::setTariffVersion(int version) {
    tariffVersion_ = version;
    hasCache_ = false; // инвалидируем кеш при смене версии тарифа
}

bool DeliveryProxy::isAvailable(const Order& order) const {
    double weight = order.getTotalWeight().getValue();
    if (weight > MAX_PROXY_WEIGHT_KG) {
        return false;
    }
    if (!availableRegion_.empty() && order.getRegion() != availableRegion_) {
        return false;
    }
    return realDelivery_->isAvailable(order);
}

Price DeliveryProxy::getCost(const Order& order) const {
    double weight = order.getTotalWeight().getValue();
    std::string region = order.getRegion();
    std::string method = realDelivery_->getName();

    // 1. Всегда проверяем доступность ПЕРЕД выдачей цены (даже если есть в кеше!)
    if (!isAvailable(order)) {
        std::string reason = (weight > MAX_PROXY_WEIGHT_KG) ? "превышен общий лимит веса"
            : (!availableRegion_.empty() && region != availableRegion_) ? "неподдерживаемый регион (" + region + ")"
            : "ограничение способа доставки (" + method + ")";
        std::string msg = "[DeliveryProxy] ОТКАЗ (" + method + "): " + reason;
        logs_.push_back(msg);
        std::cout << msg << "\n";
        throw std::invalid_argument(msg);
    }

    // 2. Проверяем попадание в кеш по ВСЕМ значимым входам тарифа
    bool isCacheValid = hasCache_
        && cachedDeliveryName_ == method
        && std::abs(cachedWeight_ - weight) < 1e-6
        && cachedRegion_ == region
        && cachedTariffVersion_ == tariffVersion_;

    if (isCacheValid) {
        std::string msg = "[DeliveryProxy] CACHE HIT (" + method + ", вес=" + std::to_string(weight) +
            " кг, регион=" + region + "): " + std::to_string(cachedPrice_.getValue()) + " коп.";
        logs_.push_back(msg);
        std::cout << msg << "\n";
        return cachedPrice_;
    }

    // 3. Cache miss -> делегируем реальной стратегии и обновляем кеш
    Price cost = realDelivery_->getCost(order);
    hasCache_ = true;
    cachedDeliveryName_ = method;
    cachedWeight_ = weight;
    cachedRegion_ = region;
    cachedTariffVersion_ = tariffVersion_;
    cachedPrice_ = cost;

    std::string msg = "[DeliveryProxy] РАСЧЁТ / CACHE MISS (" + method + ", вес=" + std::to_string(weight) +
        " кг, регион=" + region + "): " + std::to_string(cost.getValue()) + " коп.";
    logs_.push_back(msg);
    std::cout << msg << "\n";
    return cost;
}

std::string DeliveryProxy::getEstimatedTime() const {
    return realDelivery_->getEstimatedTime();
}

std::string DeliveryProxy::getName() const {
    return realDelivery_->getName() + " (через Proxy)";
}
