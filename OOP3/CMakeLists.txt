add_executable(OOP3
    src/main.cpp
    src/ShopMediator.cpp
    src/ShopFacade.cpp
    src/Command.cpp
    src/CommandHandler.cpp
)

target_include_directories(OOP3 PRIVATE include)
target_link_libraries(OOP3 PRIVATE oop2_model)
