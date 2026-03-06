#ifndef WINDOW_MANAGER_H
#define WINDOW_MANAGER_H

#include <QWidget>

class WindowManager
{
public:
    WindowManager();

    void show();

private:
    QWidget window_;
};

#endif // WINDOW_MANAGER_H
