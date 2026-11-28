#include <iostream>
#include <memory>
#include <limits>
#include <stdexcept>

// ßäðî èç ËÐ ¹1 (áèáëèîòåêà common)
#include <common/Attributes.h>
#include <common/Product.h>
#include <common/Warehouse.h>

// Ìîäóëè ËÐ ¹2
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
    std::cout << "\nÍàæìèòå Enter, ÷òîáû âåðíóòüñÿ â ìåíþ...";
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

void printMenu() {
    std::cout << "\n======================================================\n";
    std::cout << "   ÄÅÌÎÍÑÒÐÀÖÈß ËÐ ¹2 (ÍÀ ÁÀÇÅ ÊÀÒÀËÎÃÀ È ÑÊËÀÄÀ ËÐ ¹1)\n";
    std::cout << "======================================================\n";
    std::cout << "1. Ïîëíûé öèêë çàêàçà: Pending -> Paid -> Shipped -> Delivered (Observer + îáîðîò)\n";
    std::cout << "2. Ðàáîòà DeliveryProxy: ïðîâåðêà äîñòóïíîñòè, êåøèðîâàíèå (hit/miss) è ñìåíà ñòðàòåãèè\n";
    std::cout << "3. Âñå 4 àêöèè (Strategy) + ïðîâåðêà èäåìïîòåíòíîñòè ïðè ïîâòîðíîì ïåðåñ÷¸òå\n";
    std::cout << "4. Çàùèòà: ïîâòîðíàÿ îïëàòà, íåäîïóñòèìûå ñòàòóñû, îòìåíà îïëà÷åííîãî çàêàçà è ëèìèò (5 øò.)\n";
    std::cout << "5. Èíòåðàêòèâíûé êîíñòðóêòîð çàêàçà ñî ñêëàäà èç ËÐ ¹1\n";
    std::cout << "0. Âûõîä\n";
    std::cout << "======================================================\n";
    std::cout << "Âûáåðèòå ñöåíàðèé: ";
}

// Ñöåíàðèé 1: Ñâÿçêà ñî ñêëàäîì èç ËÐ ¹1 è æèçíåííûé öèêë çàêàçà (Observer)
void scenario1() {
    std::cout << "\n--- Ñöåíàðèé 1: Æèçíåííûé öèêë çàêàçà è Observer ---\n";

    // Ñîçäà¸ì òîâàðû ÷åðåç ôàáðèêè èç ËÐ ¹1 (öåíû â êîïåéêàõ!)
       // Ñîçäà¸ì òîâàðû ÷åðåç ôàáðèêè èç ËÐ ¹1 (ID ïðèñâàèâàþòñÿ àâòîìàòè÷åñêè: 1 è 2)
    SmartphoneFactory phoneFactory;
    MilkFactory milkFactory;
    auto phone = phoneFactory.createProduct(1, "iPhone 15", Price(8000000), Quantity(10), Weight(0.4));
    auto milk = milkFactory.createProduct(2, "Ìîëîêî 1ë", Price(12000), Quantity(50), Weight(1.0));

    int phoneId = phone->getId();
    int milkId = milk->getId();

    // Ïîìåùàåì òîâàðû íà ñêëàä èç ËÐ ¹1 (óêàçûâàåì âìåñòèìîñòü ñêëàäà, íàïðèìåð 10)
    Warehouse warehouse(10);
    warehouse.addProduct(std::move(phone));
    warehouse.addProduct(std::move(milk));

    OrderManager manager;
    Order* order = manager.createOrder("Ìàðèÿ", "Ñàíêò-Ïåòåðáóðã");

    // Íàõîäèì òîâàðû íà ñêëàäå ÷åðåç òâîé findById() è äîáàâëÿåì â çàêàç
    Product* foundPhone = warehouse.findById(phoneId);
    Product* foundMilk = warehouse.findById(milkId);
    if (foundPhone && foundMilk) {
        order->addItem(*foundPhone, Quantity(1)); // 80 000 ðóá., 0.4 êã
        order->addItem(*foundMilk, Quantity(2));  // 240 ðóá., 2.0 êã
    }

    auto courier = std::make_shared<CourierDelivery>();
    auto proxy = std::make_shared<DeliveryProxy>(courier, "Ñàíêò-Ïåòåðáóðã");
    order->setDelivery(proxy);

    std::cout << *order << "\n";
    std::cout << "Îáîðîò äî îïëàòû: " << (manager.getTurnover().getValue() / 100.0) << " ðóá.\n\n";

    manager.updateStatus(order->getId(), OrderStatus::Paid);
    manager.updateStatus(order->getId(), OrderStatus::Shipped);
    manager.updateStatus(order->getId(), OrderStatus::Delivered);

    std::cout << "\nÈòîãîâûé îáîðîò: " << (manager.getTurnover().getValue() / 100.0) << " ðóá.\n";
    std::cout << "Óíèêàëüíûõ êëèåíòîâ: " << manager.getCustomerCount() << "\n";
}

// Ñöåíàðèé 2: DeliveryProxy (äîñòóïíîñòü, êåø, èíâàëèäàöèÿ ïðè ñìåíå âåñà/ñòðàòåãèè)
void scenario2() {
    std::cout << "\n--- Ñöåíàðèé 2: DeliveryProxy (êåøèðîâàíèå, ëèìèòû, ñìåíà ñòðàòåãèè) ---\n";

    LaptopFactory laptopFactory;
    auto heavyLaptop = laptopFactory.createProduct(1, "Èãðîâîé íîóòáóê", Price(12000000), Quantity(5), Weight(4.0));

    OrderManager manager;
    Order* order = manager.createOrder("Èâàí", "Ìîñêâà");
    order->addItem(*heavyLaptop, Quantity(2)); // 8.0 êã

    auto post = std::make_shared<PostDelivery>(); // ëèìèò ïî÷òû: äî 10 êã
    auto proxy = std::make_shared<DeliveryProxy>(post, "Ìîñêâà");
    order->setDelivery(proxy);

    // 1-é çàïðîñ -> Cache Miss (ðàñ÷¸ò)
    std::cout << "Çàïðîñ 1 (8 êã, Ïî÷òà): " << (proxy->getCost(*order).getValue() / 100.0) << " ðóá.\n";
    // 2-é çàïðîñ ñ òåìè æå äàííûìè -> Cache Hit
    std::cout << "Çàïðîñ 2 (8 êã, Ïî÷òà): " << (proxy->getCost(*order).getValue() / 100.0) << " ðóá.\n";

    // Äîáàâëÿåì åù¸ 1 íîóòáóê -> âåñ ñòàë 12 êã (> 10 êã äëÿ Ïî÷òû) -> Proxy äîëæåí îòêàçàòü!
    order->addItem(*heavyLaptop, Quantity(1));
    std::cout << "\nÄîáàâèëè íîóòáóê, âåñ ñòàë " << order->getTotalWeight().getValue() << " êã. Ïðîáóåì Ïî÷òó:\n";
    try {
        proxy->getCost(*order);
    }
    catch (const std::exception& e) {
        std::cout << "Ïîéìàíî îæèäàåìîå èñêëþ÷åíèå: " << e.what() << "\n";
    }

    // Ìåíÿåì ñòðàòåãèþ âíóòðè Proxy íà Êóðüåðà (ëèìèò 20 êã) -> êåø èíâàëèäèðóåòñÿ, ðàñ÷¸ò ïðîõîäèò!
    std::cout << "\nÌåíÿåì ñòðàòåãèþ äîñòàâêè íà Êóðüåðà (äî 20 êã):\n";
    proxy->setDelivery(std::make_shared<CourierDelivery>());
    std::cout << "Íîâàÿ ñòîèìîñòü: " << (proxy->getCost(*order).getValue() / 100.0)
        << " ðóá., ñðîê: " << proxy->getEstimatedTime() << "\n";
        // Дополнительно для п.7 чек-листа: смена региона (инвалидация кеша) и отписка Observer
    std::cout << "\nПроверяем смену региона и отписку Observer:\n";
    Order* testOrder = manager.createOrder("Олег", "Новосибирск"); // другой регион -> отказ Proxy!
    testOrder->addItem(*heavyLaptop, Quantity(1)); // 4 кг (вес проходит, но регион чужой)
    testOrder->setDelivery(proxy);
    try {
        proxy->getCost(*testOrder);
    } catch (const std::exception& e) {
        std::cout << "[OK] Отказ по региону (кеш не сработал на чужой регион): " << e.what() << "\n";
    }

    // Отписываем OrderManager от testOrder -> оплата не должна увеличить оборот
    double turnoverBefore = manager.getTurnover().getValue() / 100.0;
    testOrder->unsubscribe(&manager);
    testOrder->setStatus(OrderStatus::Paid);
    std::cout << "[OK] После unsubscribe() оплата не изменила оборот: "
              << (manager.getTurnover().getValue() / 100.0) << " руб. (было " << turnoverBefore << ")\n";

}

// Ñöåíàðèé 3: Âñå 4 ñòðàòåãèè àêöèé + èäåìïîòåíòíîñòü ïåðåñ÷¸òà
void scenario3() {
    std::cout << "\n--- Ñöåíàðèé 3: 4 ñòðàòåãèè àêöèé è èäåìïîòåíòíîñòü ---\n";

    SmartphoneFactory phoneFactory;
    TSirtFactory tshirtFactory;
    auto phone = phoneFactory.createProduct(1, "Ñìàðòôîí", Price(5000000), Quantity(5), Weight(0.5));
    auto giftShirt = tshirtFactory.createProduct(2, "Ôèðìåííàÿ ôóòáîëêà (Ïîäàðîê)", Price(150000), Quantity(10), Weight(0.2));

    OrderManager manager;
    Order* order = manager.createOrder("Àííà", "Êàçàíü");
    order->addItem(*phone, Quantity(1)); // 50 000 ðóá.
    order->setDelivery(std::make_shared<CourierDelivery>()); // + 500 ðóá.

    std::cout << "Áàçîâûé çàêàç: " << *order << "\n\n";

    // Ïðèìåíÿåì âñå 4 àêöèè (âêëþ÷àÿ ïåðåãðóæåííûé îïåðàòîð +)
    *order + std::make_shared<PercentDiscount>(10.0);    // -5 000 ðóá. (èòîãî òîâàðû = 45 000)
    *order + std::make_shared<CashbackDiscount>(5.0);    // 5% îò 45 000 = 2 250 ðóá. áîíóñîâ
    *order + std::make_shared<FreeDeliveryDiscount>();   // äîñòàâêà 0 ðóá.
    *order + std::make_shared<GiftDiscount>(std::move(giftShirt)); // +1 ïîäàðî÷íàÿ ïîçèöèÿ

    std::cout << "Ïîñëå ïðèìåíåíèÿ 4 àêöèé (ïîçèöèé: " << order->getItems().size() << "):\n" << *order << "\n";

    // Ïðîâåðÿåì èäåìïîòåíòíîñòü: ïðèíóäèòåëüíî âûçûâàåì ïîâòîðíûé ïåðåñ÷¸ò
    order->recalculateDiscounts();
    std::cout << "Ïîñëå ïîâòîðíîãî ïåðåñ÷¸òà (ïîçèöèé: " << order->getItems().size()
        << ", áîíóñû íå óäâîèëèñü):\n" << *order << "\n";
}

// Ñöåíàðèé 4: Çàùèòà îò íåêîððåêòíûõ ïåðåõîäîâ, âîçâðàòû è ëèìèò àêòèâíûõ çàêàçîâ
void scenario4() {
    std::cout << "\n--- Ñöåíàðèé 4: Êðàéíèå ñëó÷àè, îòìåíû è ëèìèò çàêàçîâ ---\n";

    MilkFactory milkFactory;
    auto milk = milkFactory.createProduct(1, "Ìîëîêî", Price(10000), Quantity(100), Weight(1.0));

    OrderManager manager(5); // ëèìèò 5 àêòèâíûõ çàêàçîâ íà êëèåíòà
    Order* firstOrder = nullptr;

    for (int i = 1; i <= 5; ++i) {
        Order* ord = manager.createOrder("Äìèòðèé", "Åêàòåðèíáóðã");
        ord->addItem(*milk, Quantity(1));
        if (i == 1) firstOrder = ord;
    }
    std::cout << "Ñîçäàíî 5 àêòèâíûõ çàêàçîâ äëÿ êëèåíòà Äìèòðèé.\n";

    // Ïîïûòêà ñîçäàòü 6-é çàêàç
    try {
        manager.createOrder("Äìèòðèé", "Åêàòåðèíáóðã");
    }
    catch (const std::exception& e) {
        std::cout << "[OK] Ëèìèò ñðàáîòàë: " << e.what() << "\n";
    }

    // Îïëà÷èâàåì ïåðâûé çàêàç è ïðîáóåì îïëàòèòü åãî ïîâòîðíî
    manager.updateStatus(firstOrder->getId(), OrderStatus::Paid);
    double turnoverAfterPay = manager.getTurnover().getValue() / 100.0;
    manager.updateStatus(firstOrder->getId(), OrderStatus::Paid); // ïîâòîðíûé ñòàòóñ èãíîðèðóåòñÿ
    std::cout << "[OK] Îáîðîò ïîñëå ïîâòîðíîé îïëàòû íå óäâîèëñÿ: "
        << (manager.getTurnover().getValue() / 100.0) << " ðóá. (áûëî " << turnoverAfterPay << ")\n";

    // Îòìåíÿåì îïëà÷åííûé çàêàç -> îáîðîò óìåíüøàåòñÿ (âîçâðàò), à ñëîò êëèåíòà îñâîáîæäàåòñÿ!
    manager.updateStatus(firstOrder->getId(), OrderStatus::Cancelled);
    Order* sixthOrder = manager.createOrder("Äìèòðèé", "Åêàòåðèíáóðã");
    std::cout << "[OK] Ïîñëå îòìåíû ñîçäàí íîâûé çàêàç #" << sixthOrder->getId() << "\n";

    // Îòïðàâëÿåì è äîñòàâëÿåì çàêàç, çàòåì ïðîáóåì îòìåíèòü äîñòàâëåííûé
    manager.updateStatus(sixthOrder->getId(), OrderStatus::Paid);
    manager.updateStatus(sixthOrder->getId(), OrderStatus::Shipped);
    manager.updateStatus(sixthOrder->getId(), OrderStatus::Delivered);
    try {
        manager.updateStatus(sixthOrder->getId(), OrderStatus::Cancelled);
    }
    catch (const std::exception& e) {
        std::cout << "[OK] Çàïðåò îòìåíû äîñòàâëåííîãî çàêàçà ñðàáîòàë: " << e.what() << "\n";
    }
}

// Ñöåíàðèé 5: Èíòåðàêòèâíûé âûáîð äîñòàâêè è àêöèé
void scenario5() {
    std::cout << "\n--- Ñöåíàðèé 5: Èíòåðàêòèâíîå îôîðìëåíèå çàêàçà ---\n";

    LaptopFactory laptopFactory;
    auto laptop = laptopFactory.createProduct(1, "Óëüòðàáóê", Price(7500000), Quantity(3), Weight(3.0));

    OrderManager manager;
    Order* order = manager.createOrder("Ãîñòü", "Ñàíêò-Ïåòåðáóðã");
    order->addItem(*laptop, Quantity(4)); // 12 êã

    std::cout << "Ñîçäàí çàêàç âåñîì " << order->getTotalWeight().getValue() << " êã.\n";
    std::cout << "Âûáåðèòå äîñòàâêó (1 - Êóðüåð [äî 20 êã], 2 - Ñàìîâûâîç, 3 - Ïî÷òà [äî 10 êã]): ";
    int choice = 0;
    std::cin >> choice;
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    std::shared_ptr<Delivery> strategy;
    if (choice == 1) strategy = std::make_shared<CourierDelivery>();
    else if (choice == 2) strategy = std::make_shared<PickupDelivery>();
    else strategy = std::make_shared<PostDelivery>();

    auto proxy = std::make_shared<DeliveryProxy>(strategy, "Ñàíêò-Ïåòåðáóðã");
    order->setDelivery(proxy);

    try {
        std::cout << *order << "\n";
    }
    catch (const std::exception& e) {
        std::cout << "Îøèáêà ïðè ðàñ÷¸òå çàêàçà: " << e.what() << "\n";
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
            std::cout << "Ââåäèòå êîððåêòíûé íîìåð ïóíêòà!\n";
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
        default: std::cout << "Íåèçâåñòíûé ïóíêò ìåíþ.\n";
        }
    }
}
