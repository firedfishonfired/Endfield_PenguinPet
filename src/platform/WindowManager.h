#ifndef WINDOW_MANAGER_H
#define WINDOW_MANAGER_H

#include <QString>
#include <QWidget>

class AnimationPlayer;
class DragController;
class QLabel;

class WindowManager
{
public:
    WindowManager();
    ~WindowManager();

    void show();

private:
    void setup_idle_animation();
    QString resolve_assets_directory() const;

    QWidget window_;
    QLabel* sprite_label_;
    DragController* drag_controller_;
    AnimationPlayer* animation_player_;
};

#endif // WINDOW_MANAGER_H
