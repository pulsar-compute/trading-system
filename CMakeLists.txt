cmake_minimum_required(VERSION 3.25)
project(exchange VERSION 0.1.0
        DESCRIPTION "Simulated exchange: price-time FIFO matching engine and CLOB"
        LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Standard install folder names (lib, include, ...), used by the library's
# include path and by the install rules at the bottom.
include(GNUInstallDirs)

option(EXCHANGE_WARNINGS_AS_ERRORS "Treat warnings in project code as errors" OFF)
# Tests, benchmarks and examples are on when this is the main project, and
# off when another project pulls this one in, so that project doesn't have
# to download GoogleTest or Google Benchmark.
option(EXCHANGE_BUILD_TESTS "Build the tests" ${PROJECT_IS_TOP_LEVEL})
option(EXCHANGE_BUILD_BENCHMARKS "Build the benchmarks" ${PROJECT_IS_TOP_LEVEL})
option(EXCHANGE_BUILD_EXAMPLES "Build the examples" ${PROJECT_IS_TOP_LEVEL})
option(EXCHANGE_INSTALL "Generate install rules" ${PROJECT_IS_TOP_LEVEL})

# Warning flags for our own targets only. Dependencies keep their own settings.
add_library(exchange_warnings INTERFACE)
target_compile_options(exchange_warnings INTERFACE
        -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
        $<$<BOOL:${EXCHANGE_WARNINGS_AS_ERRORS}>:-Werror>)

# Library
add_library(exchange
        src/version.cpp
        src/validation.cpp
        src/clob/order_pool.cpp
        include/exchange/version.hpp
        include/exchange/types.hpp
        include/exchange/validation.hpp
        include/exchange/clob/order_node.hpp
        include/exchange/clob/price_level.hpp
        include/exchange/clob/book_side.hpp
        include/exchange/clob/order_pool.hpp)
# Same name that find_package(exchange) gives users, so in-tree code (tests,
# examples) links the library the way an outside project would.
add_library(exchange::exchange ALIAS exchange)

target_include_directories(exchange PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_features(exchange PUBLIC cxx_std_23)
# The version lives only in project() above; the library reads it from here.
target_compile_definitions(exchange PRIVATE EXCHANGE_VERSION="${PROJECT_VERSION}")
# BUILD_INTERFACE: a static library's private links still end up in its
# exported target, and exchange_warnings is never installed. Wrapping it here
# keeps it out of the exported package.
target_link_libraries(exchange PRIVATE $<BUILD_INTERFACE:exchange_warnings>)

# Dependencies are only fetched for the parts being built.
if(EXCHANGE_BUILD_TESTS OR EXCHANGE_BUILD_BENCHMARKS)
    include(FetchContent)
endif()

# Tests
if(EXCHANGE_BUILD_TESTS)
    FetchContent_Declare(googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
            URL_HASH SHA256=40d4ec942217dcc84a9ebe2a68584ada7d4a33a8ee958755763278ea1c5e18ff
            SYSTEM)
    # Don't install GoogleTest along with our library.
    set(INSTALL_GTEST OFF)
    FetchContent_MakeAvailable(googletest)

    enable_testing()
    add_executable(exchange_tests
            test/version_test.cpp
            test/types_test.cpp
            test/validation_test.cpp
            test/order_node_test.cpp
            test/price_level_test.cpp
            test/book_side_test.cpp
            test/order_pool_test.cpp)
    target_link_libraries(exchange_tests PRIVATE
            exchange::exchange exchange_warnings GTest::gtest_main)
    # The test checks the library reports the version CMake built it with.
    target_compile_definitions(exchange_tests PRIVATE EXCHANGE_VERSION="${PROJECT_VERSION}")

    # Registers each TEST() with CTest separately, so ctest reports them one by one.
    include(GoogleTest)
    gtest_discover_tests(exchange_tests)
endif()

# Benchmarks
if(EXCHANGE_BUILD_BENCHMARKS)
    FetchContent_Declare(benchmark
            URL https://github.com/google/benchmark/archive/refs/tags/v1.10.0.zip
            URL_HASH SHA256=9e0724363f7730333b9b75999443e5d15127a7eb7ff7071a1c32fc119da6b08e
            SYSTEM)
    # Only the library: no benchmark self-tests (they would want their own
    # GoogleTest) and nothing installed alongside ours.
    set(BENCHMARK_ENABLE_TESTING OFF)
    set(BENCHMARK_ENABLE_GTEST_TESTS OFF)
    set(BENCHMARK_ENABLE_INSTALL OFF)
    set(BENCHMARK_ENABLE_WERROR OFF)
    FetchContent_MakeAvailable(benchmark)

    add_executable(exchange_benchmarks benchmark/clob_benchmark.cpp)
    target_link_libraries(exchange_benchmarks PRIVATE
            exchange::exchange exchange_warnings benchmark::benchmark)
endif()

# Examples
if(EXCHANGE_BUILD_EXAMPLES)
    add_subdirectory(examples)
    target_link_libraries(exchange_example_book PRIVATE exchange_warnings)
endif()

# Install and package: lets another project use this one with
#   find_package(exchange 0.1 REQUIRED)
#   target_link_libraries(app PRIVATE exchange::exchange)
if(EXCHANGE_INSTALL)
    include(CMakePackageConfigHelpers)

    set(EXCHANGE_CMAKE_INSTALL_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/exchange)

    install(TARGETS exchange EXPORT exchangeTargets
            ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
            LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
            RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
    install(EXPORT exchangeTargets
            NAMESPACE exchange::
            DESTINATION ${EXCHANGE_CMAKE_INSTALL_DIR})

    configure_package_config_file(cmake/exchangeConfig.cmake.in
            ${CMAKE_CURRENT_BINARY_DIR}/exchangeConfig.cmake
            INSTALL_DESTINATION ${EXCHANGE_CMAKE_INSTALL_DIR})
    # Before 1.0, a minor version bump may break the API, so only accept
    # the same MAJOR.MINOR.
    write_basic_package_version_file(
            ${CMAKE_CURRENT_BINARY_DIR}/exchangeConfigVersion.cmake
            COMPATIBILITY SameMinorVersion)
    install(FILES
            ${CMAKE_CURRENT_BINARY_DIR}/exchangeConfig.cmake
            ${CMAKE_CURRENT_BINARY_DIR}/exchangeConfigVersion.cmake
            DESTINATION ${EXCHANGE_CMAKE_INSTALL_DIR})
endif()
