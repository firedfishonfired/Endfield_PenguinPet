#include <QApplication>

#include "platform/WindowManager.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    WindowManager window_manager;
    window_manager.show();

    return app.exec();
}

