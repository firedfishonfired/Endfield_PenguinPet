#ifndef WINDOW_MANAGER_H
#define WINDOW_MANAGER_H

#include <QPoint>
#include <QString>
#include <QTimer>
#include <QWidget>

#include "device/Device.h"
#include "pet/PetStateMachine.h"

class AnimationPlayer;
class AudioManager;
class DeviceSystem;
class DeviceVisualManager;
class DialogueBubbleManager;
class DragController;
class QLabel;
class QMenu;
class QAction;

class WindowManager
{
public:
    WindowManager();
    ~WindowManager();

    void show();

private:
    bool handle_idle_device_spawn();
    void play_device_state_sound(Device::State state);
    bool play_place_device_animation();
    void finalize_pending_device_spawn_request();
    void cancel_pending_device_spawn_request();
    void on_left_click_action();
    void on_right_click_action(const QPoint& global_pos);
    void on_drag_started();
    void on_drag_ended();
    void trigger_interaction_action();
    void play_click_animation();
    void play_drag_animation();
    void setup_context_menu();
    void show_context_menu(const QPoint& global_pos);
    void toggle_mute();
    void toggle_dialog_visibility();
    void quit_application();
    void refresh_context_menu_labels();
    void setup_dialogue_system();
    void setup_device_system();
    void setup_idle_animation();
    void setup_behavior();
    void play_animation_for_state(PetStateMachine::State state);
    void apply_walk_step(const QPoint& delta);
    QString resolve_assets_root_directory() const;
    QString resolve_devices_assets_root_directory() const;
    QString resolve_audio_root_directory() const;
    QString resolve_dialogue_config_path() const;

    QWidget window_;
    QLabel* sprite_label_;
    DragController* drag_controller_;
    AnimationPlayer* animation_player_;
    AudioManager* audio_manager_;
    DeviceSystem* device_system_;
    DeviceVisualManager* device_visual_manager_;
    DialogueBubbleManager* dialogue_bubble_manager_;
    PetStateMachine* state_machine_;
    PetStateMachine::WalkDirection current_walk_direction_;
    QString assets_root_directory_;
    QTimer device_update_timer_;
    bool is_click_animation_playing_;
    bool is_place_device_animation_playing_;
    bool is_drag_animation_playing_;
    bool has_pending_device_spawn_request_;
    bool is_muted_;
    bool is_dialog_visible_;
    QRect pending_device_spawn_pet_geometry_;
    QRect pending_device_spawn_available_area_;
    QMenu* context_menu_;
    QAction* mute_action_;
    QAction* dialog_action_;
    QAction* quit_action_;
};

#endif // WINDOW_MANAGER_H
