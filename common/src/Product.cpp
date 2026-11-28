#pragma once

#include <common/Product.h>
#include <common/Warehouse.h>



Product::Product(const std::string& name, const Price& price, const Quantity& quantity, const Weight& weight, const std::string& category) :
    id(nextId_++), name(name), price(price), quantity(quantity), weight(weight), category(category) {
}



