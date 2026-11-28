#pragma once

#include "IObserver.h"
#include <vector>

class OrderEvent;

class IObservable {
private:
    std::vector<IObserver*> subs_;

public:
    virtual ~IObservable() = default;
    void subscribe(IObserver* observer);
    void unsubscribe(IObserver* observer);
    void notify(const OrderEvent& event);
};
