cmake_minimum_required(VERSION 3.16)

project(desktop_pet VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

set(SOURCES
    src/main/main.cpp
    src/interaction/DragController.cpp
    src/interaction/DragController.h
    src/platform/WindowManager.cpp
    src/platform/WindowManager.h
)

add_executable(desktop_pet ${SOURCES})

target_include_directories(desktop_pet PRIVATE
    src/interaction
    src/platform
)

target_link_libraries(desktop_pet
    Qt6::Widgets
)

if(WIN32)
    set_target_properties(desktop_pet PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()
