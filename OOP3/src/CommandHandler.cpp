#include "CommandHandler.h"
#include "ShopFacade.h"

#include <algorithm>
#include <charconv>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace {

    [[noreturn]] void invalidArguments(const std::string& message) {
        throw std::invalid_argument("Invalid arguments: " + message);
    }

    bool matches(const Tokens& tokens, const char* action, const char* subject) {
        return tokens.size() >= 2 && tokens[0] == action && tokens[1] == subject;
    }

    void expectCount(const Tokens& tokens, std::size_t count) {
        if (tokens.size() != count) {
            invalidArguments("wrong number of arguments. See help");
        }
    }

    int readInt(std::string_view text, const char* name, bool signedDelta = false) {
        if (signedDelta && text.size() > 1 && text.front() == '+' &&
            text[1] != '-') {
            text.remove_prefix(1);
        }
        if (text.empty() || (!signedDelta && text.front() == '-')) {
            invalidArguments(name);
        }

        int value = 0;
        const auto end = text.data() + text.size();
        const auto result = std::from_chars(text.data(), end, value);

        if (result.ec != std::errc{} || result.ptr != end) {
            invalidArguments(name);
        }
        return value;
    }

    int readPositive(std::string_view text, const char* name) {
        const int value = readInt(text, name);
        if (value <= 0) {
            invalidArguments(name);
        }
        return value;
    }

    Price readPrice(std::string_view text) {
        const auto separator = text.find_first_of(".,");
        const int rubles = readInt(text.substr(0, separator), "price in rubles");
        int cents = 0;

        if (separator != std::string_view::npos) {
            const auto fraction = text.substr(separator + 1);
            if (fraction.empty() || fraction.size() > 2) {
                invalidArguments("price must have one or two decimal digits");
            }

            cents = readInt(fraction, "price in kopecks");
            if (fraction.size() == 1) {
                cents *= 10;
            }
        }

        const long long total = static_cast<long long>(rubles) * 100 + cents;
        if (total > std::numeric_limits<int>::max()) {
            invalidArguments("price is too large");
        }
        return Price(static_cast<int>(total));
    }

    double readDecimal(std::string text, const char* name) {
        std::replace(text.begin(), text.end(), ',', '.');
        std::istringstream input(text);
        input.imbue(std::locale::classic());

        double value = 0.0;
        if (!(input >> std::noskipws >> value) || !input.eof() ||
            !std::isfinite(value) || value < 0.0) {
            invalidArguments(name);
        }
        return value;
    }

    DeliveryMethod readDelivery(const std::string& text) {
        if (text == "courier") return DeliveryMethod::Courier;
        if (text == "post") return DeliveryMethod::Post;
        if (text == "pickup") return DeliveryMethod::Pickup;

        invalidArguments("delivery must be courier, post or pickup");
    }

    Promotion readPromotion(const std::string& text) {
        if (text == "none") return { PromotionType::None };
        if (text == "free-delivery") return { PromotionType::FreeDelivery };
        if (text == "gift") return { PromotionType::Gift };

        const auto separator = text.find(':');
        if (separator != std::string::npos) {
            const auto type = text.substr(0, separator);
            if (type == "percent" || type == "cashback") {
                const double value = readDecimal(text.substr(separator + 1),
                    "promotion percent");
                if (value > 100.0) {
                    invalidArguments("promotion percent must be between 0 and 100");
                }

                return { type == "percent" ? PromotionType::Percent
                                          : PromotionType::Cashback, value };
            }
        }

        invalidArguments("unknown promotion. See show settings");
    }

    OrderRequestItem readOrderItem(std::string_view text) {
        const auto separator = text.find(':');
        if (separator == std::string_view::npos) {
            invalidArguments("expected an order item in ID:QUANTITY format");
        }

        const int id = readPositive(text.substr(0, separator), "product ID");
        const int quantity = readPositive(text.substr(separator + 1), "item quantity");
        return { id, Quantity(quantity) };
    }

} // namespace

Tokens tokenize(const std::string& input) {
    Tokens tokens;
    std::istringstream stream(input);
    const int eof = std::char_traits<char>::eof();

    while (stream >> std::ws && stream.peek() != eof) {
        const bool quoted = stream.peek() == '"';
        std::string token;

        if (!(stream >> std::quoted(token))) {
            invalidArguments("unclosed quotation mark");
        }

        const int next = stream.peek();
        if (quoted && next != eof &&
            !std::isspace(static_cast<unsigned char>(next))) {
            invalidArguments("expected a space after the closing quote");
        }

        tokens.push_back(std::move(token));
    }

    return tokens;
}

std::optional<Command> CommandHandler::handle(const Tokens& tokens) const {
    auto command = makeCommand(tokens);
    if (command || !next_) {
        return command;
    }

    return next_->handle(tokens);
}

std::optional<Command> ProductCommandHandler::makeCommand(const Tokens& tokens) const {
    if (matches(tokens, "add", "product")) {
        expectCount(tokens, 8);
        const int warehouse = readPositive(tokens[2], "warehouse number");
        const Price price = readPrice(tokens[5]);
        const Quantity quantity(readInt(tokens[6], "quantity"));
        const Weight weight(readDecimal(tokens[7], "weight in kilograms"));

        return Command([warehouse, type = tokens[3], name = tokens[4],
            price, quantity, weight](ShopFacade& shop) {
                shop.addProduct(warehouse, type, name, price, quantity, weight);
            });
    }

    if (matches(tokens, "change", "price")) {
        expectCount(tokens, 5);
        const int warehouse = readPositive(tokens[2], "warehouse number");
        const int id = readPositive(tokens[3], "product ID");
        const Price price = readPrice(tokens[4]);

        return Command([warehouse, id, price](ShopFacade& shop) {
            shop.changePrice(warehouse, id, price);
            });
    }

    if (matches(tokens, "change", "quantity")) {
        expectCount(tokens, 5);
        const int warehouse = readPositive(tokens[2], "warehouse number");
        const int id = readPositive(tokens[3], "product ID");
        const int delta = readInt(tokens[4], "signed quantity change", true);

        return Command([warehouse, id, delta](ShopFacade& shop) {
            shop.changeQuantity(warehouse, id, delta);
            });
    }

    if (matches(tokens, "move", "product")) {
        expectCount(tokens, 5);
        const int source = readPositive(tokens[2], "source warehouse number");
        const int target = readPositive(tokens[3], "target warehouse number");
        const int id = readPositive(tokens[4], "product ID");

        return Command([source, target, id](ShopFacade& shop) {
            shop.moveProduct(source, target, id);
            });
    }

    if (matches(tokens, "remove", "product")) {
        expectCount(tokens, 4);
        const int warehouse = readPositive(tokens[2], "warehouse number");
        const int id = readPositive(tokens[3], "product ID");

        return Command([warehouse, id](ShopFacade& shop) {
            shop.removeProduct(warehouse, id);
            });
    }

    return std::nullopt;
}

std::optional<Command> OrderCommandHandler::makeCommand(const Tokens& tokens) const {
    if (matches(tokens, "create", "order")) {
        if (tokens.size() < 7) {
            invalidArguments("expected customer, region, delivery, promotion and items");
        }

        const auto delivery = readDelivery(tokens[4]);
        const auto promotion = readPromotion(tokens[5]);
        std::vector<OrderRequestItem> items;

        for (std::size_t i = 6; i < tokens.size(); ++i) {
            items.push_back(readOrderItem(tokens[i]));
        }

        return Command([customer = tokens[2], region = tokens[3],
            delivery, promotion, items = std::move(items)]
            (ShopFacade& shop) {
                shop.createOrder(customer, region, items, delivery, promotion);
            });
    }

    void (ShopFacade:: * action)(int) = nullptr;
    if (matches(tokens, "confirm", "payment")) action = &ShopFacade::confirmPayment;
    if (matches(tokens, "cancel", "order")) action = &ShopFacade::cancelOrder;
    if (matches(tokens, "ship", "order")) action = &ShopFacade::shipOrder;
    if (matches(tokens, "deliver", "order")) action = &ShopFacade::deliverOrder;

    if (!action) {
        return std::nullopt;
    }

    expectCount(tokens, 3);
    const int id = readPositive(tokens[2], "order ID");

    return Command([action, id](ShopFacade& shop) {
        (shop.*action)(id);
        });
}

std::optional<Command> InformationCommandHandler::makeCommand(
    const Tokens& tokens) const {

    if (matches(tokens, "show", "products")) {
        expectCount(tokens, 3);
        const int warehouse = readPositive(tokens[2], "warehouse number");

        return Command([warehouse](ShopFacade& shop) {
            shop.showProducts(warehouse);
            });
    }

    void (ShopFacade:: * action)() const = nullptr;
    if (matches(tokens, "show", "orders")) action = &ShopFacade::showOrders;
    if (matches(tokens, "show", "statistics")) action = &ShopFacade::showStatistics;
    if (matches(tokens, "show", "settings")) action = &ShopFacade::showSettings;

    if (action) {
        expectCount(tokens, 2);
        return Command([action](ShopFacade& shop) {
            (shop.*action)();
            });
    }

    if (!tokens.empty() && tokens[0] == "help") {
        expectCount(tokens, 1);
        return Command([](ShopFacade& shop) {
            shop.showHelp();
            });
    }

    return std::nullopt;
}