
#include <common/Warehouse.h>

#include <stdexcept>

int Product::nextId_ = 1;

void Warehouse::addProduct(std::unique_ptr<Product> product) {
    if (currentSize_ >= maxSize_) throw std::runtime_error("Склад переполнен");
    products_.push_back(std::move(product));
    currentSize_++;
}

void Warehouse::removeByIndex(size_t index) {
    if (index >= currentSize_) throw std::out_of_range("некорректный индекс товара");
    products_.erase(products_.begin() + index);
    currentSize_--;
}

void Warehouse::removeById(int id) {
    for (size_t i = 0; i < currentSize_; i++) {
        if (products_[i]->getId() == id) {
            removeByIndex(i);
            return;
        }
    }
    throw std::runtime_error("товар с таким айди не найден");
}

Product* Warehouse::findById(int id) const {
    for (size_t i = 0; i < currentSize_; i++) {
        if (products_[i]->getId() == id) return products_[i].get();
    }
    return nullptr;
}

std::vector<Product*> Warehouse::findByCategory(const std::string& category) const {
    std::vector<Product*> result;
    for (size_t i = 0; i < currentSize_; i++) {
        if (products_[i]->getCategory() == category) result.push_back(products_[i].get());
    }
    return result;
}

std::vector<Product*> Warehouse::findByPrice(int maxPrice) const {
    std::vector<Product*> result;
    for (size_t i = 0; i < currentSize_; i++) {
        if (products_[i]->getPriceValue() <= maxPrice) result.push_back(products_[i].get());
    }
    return result;
}

WarehouseIterator Warehouse::begin() const { return WarehouseIterator(products_, 0); }
WarehouseIterator Warehouse::end() const { return WarehouseIterator(products_, currentSize_); }

void Product::transferTo(Warehouse& other) { other.addProduct(this->clone()); }

// ПРАВИЛО ПЯТИ 
Warehouse::Warehouse(const Warehouse& other) : maxSize_(other.maxSize_), currentSize_(0) {
    for (size_t i = 0; i < other.currentSize_; i++) {
        products_.push_back(other.products_[i]->clone());
        currentSize_++;
    }
}

Warehouse& Warehouse::operator=(const Warehouse& other) {
    if (this == &other) return *this;
    products_.clear();
    maxSize_ = other.maxSize_;
    currentSize_ = 0;
    for (size_t i = 0; i < other.currentSize_; i++) {
        products_.push_back(other.products_[i]->clone());
        currentSize_++;
    }
    return *this;
}

// Конструктор перемещения 
Warehouse::Warehouse(Warehouse&& other) noexcept :
    products_(std::move(other.products_)), maxSize_(other.maxSize_), currentSize_(other.currentSize_) {
    other.currentSize_ = 0;
    other.maxSize_ = 0;
}

Warehouse& Warehouse::operator=(Warehouse&& other) noexcept {
    if (this == &other) return *this;
    products_ = std::move(other.products_);
    maxSize_ = other.maxSize_;
    currentSize_ = other.currentSize_;
    other.currentSize_ = 0;
    other.maxSize_ = 0;
    return *this;
}
