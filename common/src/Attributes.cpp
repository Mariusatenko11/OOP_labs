#include <common/Attributes.h>

#include <stdexcept>


Price::Price(int val) {
    if (val < 0)
        throw std::invalid_argument("цена не может быть отрицательной!");
    value = val;
}

int Price::getValue() const {
    return value;
}

void Price::setValue(int newVal) {
    if (newVal < 0)
        throw std::invalid_argument("цена не может быть отрицательной!");
    value = newVal;
}


Quantity::Quantity(int val) {
    if (val < 0)
        throw std::invalid_argument("кол-во не может быть отрицательным");
    value = val;
}

int Quantity::getValue() const {
    return value;
}

void Quantity::setValue(int newVal) {
    if (newVal < 0)
        throw std::invalid_argument("кол-во не может быть отрицательным");
    value = newVal;
}

void Quantity::change(int delta) {
    if (value + delta < 0)
        throw std::invalid_argument("кол-во не может быть отрицательным");
    value += delta;
}


Weight::Weight(double val) {
    if (val < 0)
        throw std::invalid_argument("вес не может быть отрицательной!");
    value = val;
}

double Weight::getValue() const {
    return value;
}

void Weight::setValue(double newVal) {
    if (newVal < 0)
        throw std::invalid_argument("вес не может быть отрицательной!");
    value = newVal;
}
