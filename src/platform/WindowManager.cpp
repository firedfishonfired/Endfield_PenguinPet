#include "WindowManager.h"

#include <Qt>

WindowManager::WindowManager()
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
}

void WindowManager::show()
{
    window_.show();
}
