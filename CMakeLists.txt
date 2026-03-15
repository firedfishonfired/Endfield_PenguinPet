cmake_minimum_required(VERSION 3.16)

project(desktop_pet VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Multimedia)

set(SOURCES
    src/core/main.cpp
    src/device/Device.cpp
    src/device/Device.h
    src/device/DeviceSystem.cpp
    src/device/DeviceSystem.h
    src/pet/DragController.cpp
    src/pet/DragController.h
    src/pet/PetStateMachine.cpp
    src/pet/PetStateMachine.h
    src/platform/WindowManager.cpp
    src/platform/WindowManager.h
    src/platform/DialogueBubbleManager.cpp
    src/platform/DialogueBubbleManager.h
    src/platform/AudioManager.cpp
    src/platform/AudioManager.h
    src/render/AnimationPlayer.cpp
    src/render/AnimationPlayer.h
    src/render/DeviceLifeRingWidget.cpp
    src/render/DeviceLifeRingWidget.h
    src/render/LikeParticleOverlay.cpp
    src/render/LikeParticleOverlay.h
    src/render/DeviceVisualManager.cpp
    src/render/DeviceVisualManager.h
)

add_executable(desktop_pet ${SOURCES})

target_include_directories(desktop_pet PRIVATE
    src
)

target_compile_definitions(desktop_pet PRIVATE
    PROJECT_ROOT_DIR="${CMAKE_SOURCE_DIR}"
)

target_link_libraries(desktop_pet
    Qt6::Widgets
    Qt6::Multimedia
)

if(WIN32)
    get_filename_component(QT6_INSTALL_PREFIX "${Qt6_DIR}/../../.." ABSOLUTE)
    set(QT6_MULTIMEDIA_PLUGIN_DIR "${QT6_INSTALL_PREFIX}/plugins/multimedia")

    set_target_properties(desktop_pet PROPERTIES
        WIN32_EXECUTABLE TRUE
    )

    add_custom_command(TARGET desktop_pet POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:Qt6::Multimedia>
            $<TARGET_FILE_DIR:desktop_pet>
        COMMAND ${CMAKE_COMMAND} -E make_directory
            $<TARGET_FILE_DIR:desktop_pet>/multimedia
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${QT6_MULTIMEDIA_PLUGIN_DIR}"
            $<TARGET_FILE_DIR:desktop_pet>/multimedia
    )
endif()
