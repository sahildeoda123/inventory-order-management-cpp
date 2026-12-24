cmake_minimum_required(VERSION 3.16)
project(InventoryOrderManagement LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SQLite3 REQUIRED)

add_executable(inventory_app src/main.cpp)
target_link_libraries(inventory_app PRIVATE SQLite::SQLite3)
