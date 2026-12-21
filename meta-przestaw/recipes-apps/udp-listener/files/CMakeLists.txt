cmake_minimum_required(VERSION 3.16)
project(udp-listener VERSION 1.0 LANGUAGES CXX)

include(GNUInstallDirs)

option(WITH_SYSTEMD "Enable sd_notify support via libsystemd" OFF)

add_executable(udp-listener main.cpp)
target_compile_features(udp-listener PRIVATE cxx_std_20)
target_compile_options(udp-listener PRIVATE -Wall -Wextra -Wpedantic)

if(WITH_SYSTEMD)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SYSTEMD REQUIRED IMPORTED_TARGET libsystemd)
    target_link_libraries(udp-listener PRIVATE PkgConfig::SYSTEMD)
    target_compile_definitions(udp-listener PRIVATE WITH_SYSTEMD=1)
endif()

install(TARGETS udp-listener RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
