#pragma once

class Price {
private:
	int value;
public:
	Price(int val);
	int getValue() const;
	void setValue(int newVal);
};
//класс кол-ва
class Quantity {
private:
	int value;
public:
	Quantity(int val);
	int getValue() const;
	void setValue(int newVal);
	void change(int delta);
};
// класс веса 
class Weight {
private:
	double value;
public:
	Weight(double val);
	double getValue() const;
	void setValue(double newVal);
};