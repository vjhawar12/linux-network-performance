cmake_minimum_required(VERSION 3.15)
project(lan9693_query C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBUSB REQUIRED IMPORTED_TARGET libusb-1.0)

add_library(lan9693_query SHARED 
    src/backend_MCP2210.c
    src/lan9693_query.c
    src/lan9693_spi.c
)

option(ENABLE_LOGGING "Enable debug logging for lan9693_query; remove this for high performance benchmarking" OFF)

if (ENABLE_LOGGING)
    target_compile_definitions(lan9693_query PRIVATE ENABLE_LOGGING)
endif()

target_include_directories(lan9693_query 
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_link_libraries( 
    lan9693_query PRIVATE PkgConfig::LIBUSB
)
