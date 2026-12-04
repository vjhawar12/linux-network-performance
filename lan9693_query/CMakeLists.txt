cmake_minimum_required(VERSION 3.15)
project(lan9693_query C)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBUSB REQUIRED IMPORTED_TARGET libusb-1.0)

add_library(lan9693_query SHARED 
    src/backend_MCP2210.c
    src/lan9693_query.c
    src/lan9693_spi.c
)

target_include_directories(lan9693_query PUBLIC
    include
)

target_link_libraries( 
    lan9693_query PRIVATE PkgConfig::LIBUSB
)
