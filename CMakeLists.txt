cmake_minimum_required(VERSION 3.20)

project(boost_asio_tcp_proxy
    VERSION 0.1.0
    DESCRIPTION "Minimal TCP proxy prototype using Boost.Asio"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(Boost REQUIRED COMPONENTS system)

add_executable(tcp_proxy
    src/main.cpp
)

target_link_libraries(tcp_proxy PRIVATE Boost::system)

target_compile_definitions(tcp_proxy PRIVATE
    BOOST_ASIO_NO_DEPRECATED
    _WIN32_WINNT=0x0601
)
