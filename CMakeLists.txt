# 1. Specify the minimum required CMake version
cmake_minimum_required(VERSION 3.23)

# 2. Define the project name and language
project(MyProject LANGUAGES C CXX)

# 3. Set the C/C++ standard)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBUSB REQUIRED IMPORTED_TARGET libusb-1.0)

# 4. Define the executable target and its source files
add_executable(
    linux_network_performance
    main.cpp
    02_af_packet/app.cpp
    02_af_packet/helpers.cpp
    02_af_packet/packet_generator.cpp
    02_af_packet/packet_receiver.cpp
    lan9693_query/src/lan9693_spi.c
    lan9693_query/src/lan9693_query.c
    lan9693_query/src/backend_MCP2210.c
    lan9693_query/include/switch_statistics.h
)

# 5. Attach header directories directly to the target
target_include_directories(linux_network_performance PRIVATE include)

#6. Link against libusb
target_link_libraries(
    linux_network_performance
    PRIVATE PkgConfig::LIBUSB
)
