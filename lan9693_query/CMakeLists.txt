cmake_minimum_required(VERSION 3.15)
project(lan9693_query C)

add_library(lan9693_query SHARED 
    src/backend_MCP2210.c
    src/lan9693_query.c
    src/lan9693_spi.c
)

target_include_directories(lan9693_query PUBLIC
    include
)