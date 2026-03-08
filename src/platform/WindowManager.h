#ifndef WINDOW_MANAGER_H
#define WINDOW_MANAGER_H

#include <QPoint>
#include <QString>
#include <QWidget>

#include "pet/PetStateMachine.h"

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
    void setup_behavior();
    void play_animation_for_state(PetStateMachine::State state);
    void apply_walk_step(const QPoint& delta);
    QString resolve_assets_root_directory() const;

    QWidget window_;
    QLabel* sprite_label_;
    DragController* drag_controller_;
    AnimationPlayer* animation_player_;
    PetStateMachine* state_machine_;
    QString assets_root_directory_;
};

#endif // WINDOW_MANAGER_H
