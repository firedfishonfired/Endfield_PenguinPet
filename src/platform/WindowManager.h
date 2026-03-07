#ifndef WINDOW_MANAGER_H
#define WINDOW_MANAGER_H

#include <QWidget>

class DragController;

class WindowManager
{
public:
    WindowManager();
    ~WindowManager();

    void show();

private:
    QWidget window_;
    DragController* drag_controller_;
};

#endif // WINDOW_MANAGER_H
