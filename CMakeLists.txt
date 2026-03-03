cmake_minimum_required(VERSION 3.16)
project(FirewallAssistant VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets)

add_executable(FirewallAssistant
    main.cpp
    MainWindow.cpp
    MainWindow.h
    UfwManager.cpp
    UfwManager.h
)

target_link_libraries(FirewallAssistant PRIVATE
    Qt6::Core
    Qt6::Widgets
)
