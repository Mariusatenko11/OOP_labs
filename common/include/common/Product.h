#pragma once
#include <string>
#include <memory>
#include "Attributes.h"

//объявление класса склада
class Warehouse;

// (7-63) реализация классов-атрибутов 
//класс цены 
class Product {
protected:                // для базовых классов , у которых будут "дети"
	int id;
	std::string name;
	Price price;
	Quantity quantity;
	Weight weight;
	std::string category;
	static int nextId_;   // статический счетчик ID (реализация и инициализация в cpp)
	

	//добавляем конструктор и класс делаем обстрактным
public:
	Product(const std::string& name, const Price& price, const Quantity& quantity, const Weight& weight, const std::string& category);

	virtual std::unique_ptr<Product> clone() const = 0;      //виртуальный метод
	virtual ~Product() = default; // виртуальный деструктор  

	int getId() const {
		return id;
	}
	std::string getName() const {
		return name;
	}
	int getPriceValue() const {
		return price.getValue();
	}
	std::string getCategory() const {
		return category;
	}
	Price getPrice() const { return price; }
	Quantity getQuantity() const { return quantity; }
	Weight getWeight() const { return weight; }
	void setPrice(const Price& newPrice) {
		price = newPrice;
	}
	void changeQuantity(int delta) {
		quantity.change(delta);
	}

	//метод перемещения товара на другой склад
	void transferTo(Warehouse& other);
};

//промежуточные категории 3 этап 
class Electronics : public Product {
public:
	Electronics(const std::string& name, const Price& price, const Quantity& quantity, const Weight& weight) :
		Product(name, price, quantity, weight, "electronics") {
	}
};

class Clothing : public Product {
public:
	Clothing(const std::string& name, const Price& price, const Quantity& quantity, const Weight& weight) :
		Product(name, price, quantity, weight, "clothing") {
	}
};

class Food : public Product {
public:
	Food(const std::string& name, const Price& price, const Quantity& quantity, const Weight& weight) :
		Product(name, price, quantity, weight, "food") {
	}
};

class Smartphone : public Electronics {
public:
	//конструктор передает все в Electronics
	Smartphone(const std::string& name, const Price& price, const Quantity& quantity, const Weight& weight) :
		Electronics(name, price, quantity, weight) {
	}

	//метод clone
	std::unique_ptr<Product> clone() const override {
		return std::make_unique<Smartphone>(*this);
	}
};

class Laptop : public Electronics {
public:
	//конструктор передает все в Electronics
	Laptop(const std::string& name, const Price& price, const Quantity& quantity, const Weight& weight) :
		Electronics(name, price, quantity, weight) {
	}

	//метод clone
	std::unique_ptr<Product> clone() const override {
		return std::make_unique<Laptop>(*this);
	}
};

class TSirt : public Clothing {
public:
	//конструктор передает все в 
	TSirt(const std::string& name, const Price& price, const Quantity& quantity, const Weight& weight) :
		Clothing(name, price, quantity, weight) {
	}

	//метод clone
	std::unique_ptr<Product> clone() const override {
		return std::make_unique<TSirt>(*this);
	}
};

class Jacket : public Clothing {
public:
	//конструктор передает все в 
	Jacket(const std::string& name, const Price& price, const Quantity& quantity, const Weight& weight) :
		Clothing(name, price, quantity, weight) {
	}

	//метод clone
	std::unique_ptr<Product> clone() const override {
		return std::make_unique<Jacket>(*this);
	}
};

class Milk : public Food {
public:
	//конструктор передает все в 
	Milk(const std::string& name, const Price& price, const Quantity& quantity, const Weight& weight) :
		Food(name, price, quantity, weight) {
	}

	//метод clone
	std::unique_ptr<Product> clone() const override {
		return std::make_unique<Milk>(*this);
	}
};

class Bread : public Food {
public:
	//конструктор передает все в 
	Bread(const std::string& name, const Price& price, const Quantity& quantity, const Weight& weight) :
		Food(name, price, quantity, weight) {
	}

	//метод clone
	std::unique_ptr<Product> clone() const override {
		return std::make_unique<Bread>(*this);
	}
};

//паттерн "абстрактная фабрика" 8 этап
class ProductFactory {
public:
	virtual ~ProductFactory() = default;  //виртуальный диструктор
	virtual std::unique_ptr<Product> createProduct(int id, const std::string& name, const Price& price, const Quantity& quantity, const Weight& weight) const = 0;
};

class SmartphoneFactory : public ProductFactory {
public:
	std::unique_ptr<Product> createProduct(int id, const std::string& name, const Price& price, const Quantity& quantity, const Weight& weight) const override {
		return std::make_unique<Smartphone>(name, price, quantity, weight);
	}
};

class LaptopFactory : public ProductFactory {
public:
	std::unique_ptr<Product> createProduct(int id, const std::string& name, const Price& price, const Quantity& quantity, const Weight& weight) const override {
		return std::make_unique<Laptop>(name, price, quantity, weight);
	}
};

class TSirtFactory : public ProductFactory {
public:
	std::unique_ptr<Product> createProduct(int id, const std::string& name, const Price& price, const Quantity& quantity, const Weight& weight) const override {
		return std::make_unique<TSirt>(name, price, quantity, weight);
	}
};

class JacketFactory : public ProductFactory {
public:
	std::unique_ptr<Product> createProduct(int id, const std::string& name, const Price& price, const Quantity& quantity, const Weight& weight) const override {
		return std::make_unique<Jacket>(name, price, quantity, weight);
	}
};

class MilkFactory : public ProductFactory {
public:
	std::unique_ptr<Product> createProduct(int id, const std::string& name, const Price& price, const Quantity& quantity, const Weight& weight) const override {
		return std::make_unique<Milk>(name, price, quantity, weight);
	}
};

class BreadFactory : public ProductFactory {
public:
	std::unique_ptr<Product> createProduct(int id, const std::string& name, const Price& price, const Quantity& quantity, const Weight& weight) const override {
		return std::make_unique<Bread>(name, price, quantity, weight);
	}
};

