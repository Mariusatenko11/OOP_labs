#pragma once

#include "Delivery.h"
#include <memory>
#include <string>
#include <vector>

class DeliveryProxy : public Delivery {
private:
    std::shared_ptr<Delivery> realDelivery_;
    std::string availableRegion_;
    int tariffVersion_ = 1;

    // Параметры для валидации кеша (учитываем все входы тарифа)
    mutable bool hasCache_ = false;
    mutable std::string cachedDeliveryName_;
    mutable double cachedWeight_ = -1.0;
    mutable std::string cachedRegion_;
    mutable int cachedTariffVersion_ = -1;
    mutable Price cachedPrice_{ 0 };

    // Журнал логических событий (расчёт / cache hit / отказ)
    mutable std::vector<std::string> logs_;

public:
    DeliveryProxy(std::shared_ptr<Delivery> delivery, std::string region, int tariffVersion = 1);

    // Возможность заменить стратегию доставки (требование Этапа 3, п. 10)
    void setDelivery(std::shared_ptr<Delivery> delivery);
    void setTariffVersion(int version);

    Price getCost(const Order& order) const override;
    std::string getEstimatedTime() const override;
    bool isAvailable(const Order& order) const override;
    std::string getName() const override;

    // Доступ к журналу событий для проверки на защите
    const std::vector<std::string>& getLogs() const { return logs_; }
    void clearLogs() { logs_.clear(); }
};
