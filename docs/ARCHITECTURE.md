# Architecture

The system follows a modular architecture.

## Core Modules

PetController
Main coordinator of the pet.

BehaviorSystem
Controls the pet behavior logic.

AnimationSystem
Plays sprite animations.

InteractionSystem
Handles mouse events.

WindowManager
Handles the transparent window.

TrayManager
Handles system tray.

## Update Loop

Main Loop

PetController
    update behavior
    update animation
    update position