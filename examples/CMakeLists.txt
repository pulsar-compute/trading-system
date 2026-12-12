# Built two ways:
# - in-tree, from the top-level CMakeLists.txt, where exchange::exchange is
#   the alias of the library target;
# - on its own, against an installed package (the CI "package" job), where
#   exchange::exchange comes from find_package. This checks that the install
#   works.
cmake_minimum_required(VERSION 3.25)

# CMAKE_SOURCE_DIR is this folder only when it is the top of the build.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(exchange_examples LANGUAGES CXX)
    set(CMAKE_CXX_STANDARD 23)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)
    find_package(exchange 0.1 REQUIRED CONFIG)
endif()

add_executable(exchange_example_book book.cpp)
target_link_libraries(exchange_example_book PRIVATE exchange::exchange)
