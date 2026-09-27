cmake_minimum_required(VERSION 3.20)
project(BookLite VERSION 1.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(WIN32)
    add_compile_definitions(_WIN32_WINNT=0x0A00)
endif()

find_package(Boost REQUIRED COMPONENTS system thread)
find_package(OpenSSL REQUIRED)
find_package(CURL REQUIRED)
find_package(Threads REQUIRED)

set(BOOKLITE_SOURCES
    src/main.cpp
    src/BinanceWebSocketClient.cpp
    src/OrderBook.cpp
    src/EventLogger.cpp
    src/ReplayTool.cpp
    src/CLIStats.cpp
)

add_executable(BookLite ${BOOKLITE_SOURCES})
target_include_directories(BookLite PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_link_libraries(BookLite PRIVATE
    Boost::system
    Boost::thread
    OpenSSL::SSL
    OpenSSL::Crypto
    CURL::libcurl
    Threads::Threads
)

if(WIN32)
    target_link_libraries(BookLite PRIVATE ws2_32 crypt32)
endif()

option(BOOKLITE_BUILD_TESTS "Build BookLite unit tests" ON)
if(BOOKLITE_BUILD_TESTS)
    enable_testing()
    add_executable(OrderBookTests
        tests/OrderBookTests.cpp
        src/OrderBook.cpp
    )
    target_include_directories(OrderBookTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(OrderBookTests PRIVATE Threads::Threads)
    add_test(NAME OrderBookTests COMMAND OrderBookTests)
endif()
