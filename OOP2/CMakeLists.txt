add_executable(OOP2
    src/main.cpp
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

target_include_directories(OOP2 PRIVATE include)
target_link_libraries(OOP2 PRIVATE common)
