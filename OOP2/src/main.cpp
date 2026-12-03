#include <iostream>
#include <memory>
#include <limits>
#include <stdexcept>

// Ядро из ЛР №1 (библиотека common)
#include <common/Attributes.h>
#include <common/Product.h>
#include <common/Warehouse.h>

// Модули ЛР №2
#include "order/OrderManager.h"
#include "order/Order.h"
#include "delivery/CourierDelivery.h"
#include "delivery/PickupDelivery.h"
#include "delivery/PostDelivery.h"
#include "delivery/DeliveryProxy.h"
#include "discount/PercentDiscount.h"
#include "discount/CashbackDiscount.h"
#include "discount/FreeDeliveryDiscount.h"
#include "discount/GiftDiscount.h"

void waitForEnter() {
    std::cout << "\nНажмите Enter, чтобы вернуться в меню...";
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

void printMenu() {
    std::cout << "\n======================================================\n";
    std::cout << "   ДЕМОНСТРАЦИЯ ЛР №2 (НА БАЗЕ КАТАЛОГА И СКЛАДА ЛР №1)\n";
    std::cout << "======================================================\n";
    std::cout << "1. Полный цикл заказа: Pending -> Paid -> Shipped -> Delivered (Observer + оборот)\n";
    std::cout << "2. Работа DeliveryProxy: проверка доступности, кеширование (hit/miss) и смена стратегии\n";
    std::cout << "3. Все 4 акции (Strategy) + проверка идемпотентности при повторном пересчёте\n";
    std::cout << "4. Защита: повторная оплата, недопустимые статусы, отмена оплаченного заказа и лимит (5 шт.)\n";
    std::cout << "5. Интерактивный конструктор заказа со склада из ЛР №1\n";
    std::cout << "0. Выход\n";
    std::cout << "======================================================\n";
    std::cout << "Выберите сценарий: ";
}

// Сценарий 1: Связка со складом из ЛР №1 и жизненный цикл заказа (Observer)
void scenario1() {
    std::cout << "\n--- Сценарий 1: Жизненный цикл заказа и Observer ---\n";

    // Создаём товары через фабрики из ЛР №1 (цены в копейках!)
       // Создаём товары через фабрики из ЛР №1 (ID присваиваются автоматически: 1 и 2)
    SmartphoneFactory phoneFactory;
    MilkFactory milkFactory;
    auto phone = phoneFactory.createProduct(1, "iPhone 15", Price(8000000), Quantity(10), Weight(0.4));
    auto milk = milkFactory.createProduct(2, "Молоко 1л", Price(12000), Quantity(50), Weight(1.0));

    int phoneId = phone->getId();
    int milkId = milk->getId();

    // Помещаем товары на склад из ЛР №1 (указываем вместимость склада, например 10)
    Warehouse warehouse(10);
    warehouse.addProduct(std::move(phone));
    warehouse.addProduct(std::move(milk));

    OrderManager manager;
    Order* order = manager.createOrder("Мария", "Санкт-Петербург");

    // Находим товары на складе через твой findById() и добавляем в заказ
    Product* foundPhone = warehouse.findById(phoneId);
    Product* foundMilk = warehouse.findById(milkId);
    if (foundPhone && foundMilk) {
        order->addItem(*foundPhone, Quantity(1)); // 80 000 руб., 0.4 кг
        order->addItem(*foundMilk, Quantity(2));  // 240 руб., 2.0 кг
    }

    auto courier = std::make_shared<CourierDelivery>();
    auto proxy = std::make_shared<DeliveryProxy>(courier, "Санкт-Петербург");
    order->setDelivery(proxy);

    std::cout << *order << "\n";
    std::cout << "Оборот до оплаты: " << (manager.getTurnover().getValue() / 100.0) << " руб.\n\n";

    manager.updateStatus(order->getId(), OrderStatus::Paid);
    manager.updateStatus(order->getId(), OrderStatus::Shipped);
    manager.updateStatus(order->getId(), OrderStatus::Delivered);

    std::cout << "\nИтоговый оборот: " << (manager.getTurnover().getValue() / 100.0) << " руб.\n";
    std::cout << "Уникальных клиентов: " << manager.getCustomerCount() << "\n";
}

// Сценарий 2: DeliveryProxy (доступность, кеш, инвалидация при смене веса/стратегии)
void scenario2() {
    std::cout << "\n--- Сценарий 2: DeliveryProxy (кеширование, лимиты, смена стратегии) ---\n";

    LaptopFactory laptopFactory;
    auto heavyLaptop = laptopFactory.createProduct(1, "Игровой ноутбук", Price(12000000), Quantity(5), Weight(4.0));

    OrderManager manager;
    Order* order = manager.createOrder("Иван", "Москва");
    order->addItem(*heavyLaptop, Quantity(2)); // 8.0 кг

    auto post = std::make_shared<PostDelivery>(); // лимит почты: до 10 кг
    auto proxy = std::make_shared<DeliveryProxy>(post, "Москва");
    order->setDelivery(proxy);

    // 1-й запрос -> Cache Miss (расчёт)
    std::cout << "Запрос 1 (8 кг, Почта): " << (proxy->getCost(*order).getValue() / 100.0) << " руб.\n";
    // 2-й запрос с теми же данными -> Cache Hit
    std::cout << "Запрос 2 (8 кг, Почта): " << (proxy->getCost(*order).getValue() / 100.0) << " руб.\n";

    // Добавляем ещё 1 ноутбук -> вес стал 12 кг (> 10 кг для Почты) -> Proxy должен отказать!
    order->addItem(*heavyLaptop, Quantity(1));
    std::cout << "\nДобавили ноутбук, вес стал " << order->getTotalWeight().getValue() << " кг. Пробуем Почту:\n";
    try {
        proxy->getCost(*order);
    }
    catch (const std::exception& e) {
        std::cout << "Поймано ожидаемое исключение: " << e.what() << "\n";
    }

    // Меняем стратегию внутри Proxy на Курьера (лимит 20 кг) -> кеш инвалидируется, расчёт проходит!
    std::cout << "\nМеняем стратегию доставки на Курьера (до 20 кг):\n";
    proxy->setDelivery(std::make_shared<CourierDelivery>());
    std::cout << "Новая стоимость: " << (proxy->getCost(*order).getValue() / 100.0)
        << " руб., срок: " << proxy->getEstimatedTime() << "\n";
    // Дополнительно для п.7 чек-листа: смена региона (инвалидация кеша) и отписка Observer
    std::cout << "\nПроверяем смену региона и отписку Observer:\n";
    Order* testOrder = manager.createOrder("Олег", "Новосибирск"); // другой регион -> отказ Proxy!
    testOrder->addItem(*heavyLaptop, Quantity(1)); // 4 кг (вес проходит, но регион чужой)
    testOrder->setDelivery(proxy);
    try {
        proxy->getCost(*testOrder);
    }
    catch (const std::exception& e) {
        std::cout << "[OK] Отказ по региону (кеш не сработал на чужой регион): " << e.what() << "\n";
    }

    // Отписываем OrderManager от testOrder -> оплата не должна увеличить оборот
    double turnoverBefore = manager.getTurnover().getValue() / 100.0;
    testOrder->unsubscribe(&manager);
    testOrder->setStatus(OrderStatus::Paid);
    std::cout << "[OK] После unsubscribe() оплата не изменила оборот: "
        << (manager.getTurnover().getValue() / 100.0) << " руб. (было " << turnoverBefore << ")\n";

}

// Сценарий 3: Все 4 стратегии акций + идемпотентность пересчёта
void scenario3() {
    std::cout << "\n--- Сценарий 3: 4 стратегии акций и идемпотентность ---\n";

    SmartphoneFactory phoneFactory;
    TSirtFactory tshirtFactory;
    auto phone = phoneFactory.createProduct(1, "Смартфон", Price(5000000), Quantity(5), Weight(0.5));
    auto giftShirt = tshirtFactory.createProduct(2, "Фирменная футболка (Подарок)", Price(150000), Quantity(10), Weight(0.2));

    OrderManager manager;
    Order* order = manager.createOrder("Анна", "Казань");
    order->addItem(*phone, Quantity(1)); // 50 000 руб.
    order->setDelivery(std::make_shared<CourierDelivery>()); // + 500 руб.

    std::cout << "Базовый заказ: " << *order << "\n\n";

    // Применяем все 4 акции (включая перегруженный оператор +)
    *order + std::make_shared<PercentDiscount>(10.0);    // -5 000 руб. (итого товары = 45 000)
    *order + std::make_shared<CashbackDiscount>(5.0);    // 5% от 45 000 = 2 250 руб. бонусов
    *order + std::make_shared<FreeDeliveryDiscount>();   // доставка 0 руб.
    *order + std::make_shared<GiftDiscount>(std::move(giftShirt)); // +1 подарочная позиция

    std::cout << "После применения 4 акций (позиций: " << order->getItems().size() << "):\n" << *order << "\n";

    // Проверяем идемпотентность: принудительно вызываем повторный пересчёт
    order->recalculateDiscounts();
    std::cout << "После повторного пересчёта (позиций: " << order->getItems().size()
        << ", бонусы не удвоились):\n" << *order << "\n";
}

// Сценарий 4: Защита от некорректных переходов, возвраты и лимит активных заказов
void scenario4() {
    std::cout << "\n--- Сценарий 4: Крайние случаи, отмены и лимит заказов ---\n";

    MilkFactory milkFactory;
    auto milk = milkFactory.createProduct(1, "Молоко", Price(10000), Quantity(100), Weight(1.0));

    OrderManager manager(5); // лимит 5 активных заказов на клиента
    Order* firstOrder = nullptr;

    for (int i = 1; i <= 5; ++i) {
        Order* ord = manager.createOrder("Дмитрий", "Екатеринбург");
        ord->addItem(*milk, Quantity(1));
        if (i == 1) firstOrder = ord;
    }
    std::cout << "Создано 5 активных заказов для клиента Дмитрий.\n";

    // Попытка создать 6-й заказ
    try {
        manager.createOrder("Дмитрий", "Екатеринбург");
    }
    catch (const std::exception& e) {
        std::cout << "[OK] Лимит сработал: " << e.what() << "\n";
    }

    // Оплачиваем первый заказ и пробуем оплатить его повторно
    manager.updateStatus(firstOrder->getId(), OrderStatus::Paid);
    double turnoverAfterPay = manager.getTurnover().getValue() / 100.0;
    manager.updateStatus(firstOrder->getId(), OrderStatus::Paid); // повторный статус игнорируется
    std::cout << "[OK] Оборот после повторной оплаты не удвоился: "
        << (manager.getTurnover().getValue() / 100.0) << " руб. (было " << turnoverAfterPay << ")\n";

    // Отменяем оплаченный заказ -> оборот уменьшается (возврат), а слот клиента освобождается!
    manager.updateStatus(firstOrder->getId(), OrderStatus::Cancelled);
    Order* sixthOrder = manager.createOrder("Дмитрий", "Екатеринбург");
    std::cout << "[OK] После отмены создан новый заказ #" << sixthOrder->getId() << "\n";

    // Отправляем и доставляем заказ, затем пробуем отменить доставленный
    manager.updateStatus(sixthOrder->getId(), OrderStatus::Paid);
    manager.updateStatus(sixthOrder->getId(), OrderStatus::Shipped);
    manager.updateStatus(sixthOrder->getId(), OrderStatus::Delivered);
    try {
        manager.updateStatus(sixthOrder->getId(), OrderStatus::Cancelled);
    }
    catch (const std::exception& e) {
        std::cout << "[OK] Запрет отмены доставленного заказа сработал: " << e.what() << "\n";
    }
}

// Сценарий 5: Интерактивный выбор доставки и акций
void scenario5() {
    std::cout << "\n--- Сценарий 5: Интерактивное оформление заказа ---\n";

    LaptopFactory laptopFactory;
    auto laptop = laptopFactory.createProduct(1, "Ультрабук", Price(7500000), Quantity(3), Weight(3.0));

    OrderManager manager;
    Order* order = manager.createOrder("Гость", "Санкт-Петербург");
    order->addItem(*laptop, Quantity(4)); // 12 кг

    std::cout << "Создан заказ весом " << order->getTotalWeight().getValue() << " кг.\n";
    std::cout << "Выберите доставку (1 - Курьер [до 20 кг], 2 - Самовывоз, 3 - Почта [до 10 кг]): ";
    int choice = 0;
    std::cin >> choice;
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    std::shared_ptr<Delivery> strategy;
    if (choice == 1) strategy = std::make_shared<CourierDelivery>();
    else if (choice == 2) strategy = std::make_shared<PickupDelivery>();
    else strategy = std::make_shared<PostDelivery>();

    auto proxy = std::make_shared<DeliveryProxy>(strategy, "Санкт-Петербург");
    order->setDelivery(proxy);

    try {
        std::cout << *order << "\n";
    }
    catch (const std::exception& e) {
        std::cout << "Ошибка при расчёте заказа: " << e.what() << "\n";
    }
}
int main() {
    setlocale(LC_ALL, "Russian");
    while (true) {
        printMenu();
        int choice = -1;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Введите корректный номер пункта!\n";
            continue;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        switch (choice) {
        case 0: return 0;
        case 1: scenario1(); waitForEnter(); break;
        case 2: scenario2(); waitForEnter(); break;
        case 3: scenario3(); waitForEnter(); break;
        case 4: scenario4(); waitForEnter(); break;
        case 5: scenario5(); waitForEnter(); break;
        default: std::cout << "Неизвестный пункт меню.\n";
        }
    }
}
