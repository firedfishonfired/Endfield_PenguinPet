#include "WindowManager.h"

#include <Qt>

#include "pet/DragController.h"

WindowManager::WindowManager()
    : drag_controller_(nullptr)
{
    window_.setWindowFlags(
        Qt::FramelessWindowHint |
        Qt::WindowStaysOnTopHint |
        Qt::Tool
    );

    window_.setAttribute(Qt::WA_TranslucentBackground, true);
    window_.setAttribute(Qt::WA_NoSystemBackground, true);
    window_.setAutoFillBackground(false);
    window_.resize(220, 220);

    drag_controller_ = new DragController(&window_);
}

WindowManager::~WindowManager()
{
    delete drag_controller_;
    drag_controller_ = nullptr;
}

void WindowManager::show()
{
    window_.show();
}

