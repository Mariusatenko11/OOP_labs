#pragma once
#include <vector>
#include <memory>
#include "Product.h"

//9 этап собстренный итератор для склада 
class WarehouseIterator {
private:
	const std::vector<std::unique_ptr<Product>>& items_;  //храниться ссылка на вектор указателей склада
	size_t index_;
public:
	//конструктор , запоминает вектор склада и начальную ячейку
	WarehouseIterator(const std::vector<std::unique_ptr<Product>>& items, size_t index) : items_(items), index_(index) {}
	//метод operator++
	WarehouseIterator& operator++() {
		index_++;
		return *this;
	}
	//метод получения товара operator*()
	const std::unique_ptr<Product>& operator*() const {
		return items_[index_];
	}
	//метод сравнения operator!=
	bool operator!=(const WarehouseIterator& other) const {
		return index_ != other.index_;
	}
	bool operator==(const WarehouseIterator& other) const {
		return index_ == other.index_;
	}

};

//класс склада 5 этап 
class Warehouse {
private:
	std::vector<std::unique_ptr<Product>> products_; //динам массив , умный указатель на товар , 
	size_t maxSize_; //size_t это тип данных для целых чисел , вместимость склада 
	size_t currentSize_; //кол-во товаров на складе сейчас 
public:
	Warehouse(size_t maxSize) : maxSize_(maxSize), currentSize_(0) {}
	//добавление товара на склад , метод addProduct 
	void addProduct(std::unique_ptr<Product> product);
	//метод удаления по индексу removeByIndex 
	void removeByIndex(size_t index);
	//удаление товара по Id (removeById)
	void removeById(int id);

	//методы поиска товаров 
	//поиск одного товара по его Id
	Product* findById(int id) const;

	std::vector<Product*> findByCategory(const std::string& category) const;
	std::vector<Product*> findByPrice(int maxPrice) const;

	WarehouseIterator begin() const;
	WarehouseIterator end() const;


	//7 этап Правило пяти для класса Warehouse.
	//деструктор
	~Warehouse() = default;
	//конструктор копирования 
	Warehouse(const Warehouse& other);
	//оператор присваивания копированием 
	Warehouse& operator= (const Warehouse& other);
	//конструктор перемещения 
	Warehouse(Warehouse&& other) noexcept;
	//оператор пресваивания перемещением
	Warehouse& operator= (Warehouse&& other) noexcept;

};
