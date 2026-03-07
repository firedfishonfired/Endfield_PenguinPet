#ifndef WINDOW_MANAGER_H
#define WINDOW_MANAGER_H

#include <QPoint>
#include <QString>
#include <QWidget>

class AnimationPlayer;
class DragController;
class QLabel;
class PetStateMachine;

class WindowManager
{
public:
    WindowManager();
    ~WindowManager();

    void show();

private:
    void setup_idle_animation();
    void setup_behavior();
    void apply_walk_step(const QPoint& delta);
    QString resolve_assets_directory() const;

    QWidget window_;
    QLabel* sprite_label_;
    DragController* drag_controller_;
    AnimationPlayer* animation_player_;
    PetStateMachine* state_machine_;
};

#endif // WINDOW_MANAGER_H
