#include "CommandHandler.h"
#include "ShopFacade.h"

#include <common/Warehouse.h>
#include "order/OrderManager.h"

#include <exception>
#include <iostream>
#include <string>


namespace {

    void executeInput(const Tokens& tokens, const CommandHandler& handler,
        ShopFacade& shop) {
        const auto command = handler.handle(tokens);

        if (command) {
            command->execute(shop);
        }
        else {
            std::cout << "Error: unknown command. Type help.\n";
        }
    }

    void runDemo(const CommandHandler& handler, ShopFacade& shop) {
        const char* commands[] = {
            "add product 1 Smartphone \"Test phone\" 1000 3 0.3",
            "show products 1",
            "create order \"Anna\" Moscow pickup none 1:2",
            "show products 1",
            "confirm payment 1",
            "ship order 1",
            "show products 1",
            "show statistics"
        };

        std::cout << "\nДемонстрация оформления заказа\n";

        for (const char* command : commands) {
            std::cout << "\n> " << command << '\n';
            executeInput(tokenize(command), handler, shop);
        }
    }

} // namespace

int main() {
    setlocale(LC_ALL, "Russian");
    Warehouse mainWarehouse(100);
    Warehouse secondWarehouse(100);
    OrderManager orderManager;

    ShopMediator mediator(mainWarehouse, secondWarehouse, orderManager);
    ShopFacade shop(mediator, std::cout, "Moscow");

    InformationCommandHandler informationHandler;
    OrderCommandHandler orderHandler(&informationHandler);
    ProductCommandHandler productHandler(&orderHandler);

    std::cout << "=== Магазин и склад ===\n"
        << "1. Запустить демонстрацию\n"
        << "2. Ввести команды вручную\n"
        << "0. Выйти\n";

    std::string input;
    while (std::cout << "	Выберите режим: " && std::getline(std::cin, input)) {
        if (input == "0") {
            return 0;
        }
        if (input == "1" || input == "2") {
            break;
        }
        std::cout << "Введите 1, 2 или 0.\n";
    }

    if (!std::cin) {
        return 0;
    }

    if (input == "1") {
        try {
            runDemo(productHandler, shop);
        }
        catch (const std::exception& error) {
            std::cout << "	Демонстрация прервана: " << error.what() << '\n';
        }
    }

    std::cout << "\nВведите help для списка команд или exit для выхода.\n";

    while (std::cout << "> " && std::getline(std::cin, input)) {
        try {
            const Tokens tokens = tokenize(input);
            if (tokens.empty()) {
                continue;
            }
            if (tokens.size() == 1 && tokens[0] == "exit") {
                break;
            }

            executeInput(tokens, productHandler, shop);
        }
        catch (const std::exception& error) {
            std::cout << "Error: " << error.what() << '\n';
        }
    }

    return 0;
}