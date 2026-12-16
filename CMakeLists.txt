cmake_minimum_required(VERSION 3.25)
project(trading_system LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

enable_testing()
add_executable(order_book_test test/order_book_test.cpp)
target_include_directories(order_book_test PRIVATE include)
target_compile_options(order_book_test PRIVATE -Wall -Wextra -Wpedantic)
add_test(NAME order_book_test COMMAND order_book_test)
