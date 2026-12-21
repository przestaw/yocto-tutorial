cmake_minimum_required(VERSION 3.16)
project(quote-collector VERSION 1.0 LANGUAGES CXX)

include(GNUInstallDirs)

find_package(CURL REQUIRED)

add_executable(quote-collector main.cpp)
target_compile_features(quote-collector PRIVATE cxx_std_20)
target_compile_options(quote-collector PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(quote-collector PRIVATE CURL::libcurl)

install(TARGETS quote-collector RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
