#include "observer/IObservable.h"
#include "observer/IObserver.h"
#include <algorithm>
#include <stdexcept>

void IObservable::subscribe(IObserver* observer) {
    if (!observer) {
        throw std::invalid_argument("IObservable::subscribe: наблюдатель не может быть nullptr");
    }
    auto it = std::find(subs_.begin(), subs_.end(), observer);
    if (it == subs_.end()) {
        subs_.push_back(observer); // защита от дублирования подписки
    }
}

void IObservable::unsubscribe(IObserver* observer) {
    auto it = std::find(subs_.begin(), subs_.end(), observer);
    if (it == subs_.end()) {
        throw std::invalid_argument("IObservable::unsubscribe: наблюдатель не найден");
    }
    subs_.erase(it);
}

void IObservable::notify(const OrderEvent& event) {
    for (auto* sub : subs_) {
        sub->onOrderEvent(event);
    }
}
