add_library(oop2_model STATIC
    src/delivery/CourierDelivery.cpp
    src/delivery/PickupDelivery.cpp
    src/delivery/PostDelivery.cpp
    src/delivery/DeliveryProxy.cpp
    src/discount/PercentDiscount.cpp
    src/discount/CashbackDiscount.cpp
    src/discount/FreeDeliveryDiscount.cpp
    src/discount/GiftDiscount.cpp
    src/observer/IObservable.cpp
    src/order/OrderEvent.cpp
    src/order/Order.cpp
    src/order/OrderManager.cpp
)

target_include_directories(oop2_model PUBLIC include)
target_link_libraries(oop2_model PUBLIC common)

add_executable(OOP2 src/main.cpp)
target_link_libraries(OOP2 PRIVATE oop2_model)