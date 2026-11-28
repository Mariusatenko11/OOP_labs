add_library(common STATIC
    src/Attributes.cpp
    src/Product.cpp
    src/Warehouse.cpp
)

target_include_directories(common PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
