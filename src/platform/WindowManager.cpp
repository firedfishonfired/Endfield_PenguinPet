#include "WindowManager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QLabel>
#include <QMenu>
#include <QScreen>
#include <Qt>
#include <QAction>

#include "device/DeviceSystem.h"
#include "platform/AudioManager.h"
#include "platform/DialogueBubbleManager.h"
#include "pet/DragController.h"
#include "pet/PetStateMachine.h"
#include "render/AnimationPlayer.h"
#include "render/DeviceVisualManager.h"

WindowManager::WindowManager()
    : sprite_label_(nullptr),
      drag_controller_(nullptr),
      animation_player_(nullptr),
      audio_manager_(nullptr),
      device_system_(nullptr),
      device_visual_manager_(nullptr),
      dialogue_bubble_manager_(nullptr),
      state_machine_(nullptr),
      current_walk_direction_(PetStateMachine::WalkDirection::Right),
      assets_root_directory_(resolve_assets_root_directory()),
      is_click_animation_playing_(false),
      is_place_device_animation_playing_(false),
      is_drag_animation_playing_(false),
      has_pending_device_spawn_request_(false),
      is_muted_(false),
      is_dialog_visible_(true),
      context_menu_(nullptr),
      mute_action_(nullptr),
      dialog_action_(nullptr),
      quit_action_(nullptr)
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

    sprite_label_ = new QLabel(&window_);
    sprite_label_->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    sprite_label_->setAlignment(Qt::AlignCenter);
    sprite_label_->setGeometry(0, 0, window_.width(), window_.height());

    drag_controller_ = new DragController(&window_);
    QObject::connect(drag_controller_, &DragController::left_clicked, &window_, [this]() {
        on_left_click_action();
    });
    QObject::connect(drag_controller_, &DragController::right_clicked, &window_, [this](const QPoint& global_pos) {
        on_right_click_action(global_pos);
    });
    QObject::connect(drag_controller_, &DragController::drag_started, &window_, [this]() {
        on_drag_started();
    });
    QObject::connect(drag_controller_, &DragController::drag_ended, &window_, [this]() {
        on_drag_ended();
    });

    setup_context_menu();
    audio_manager_ = new AudioManager(resolve_audio_root_directory(), &window_);
    audio_manager_->set_muted(is_muted_);
    setup_device_system();
    setup_dialogue_system();
    setup_idle_animation();
    setup_behavior();
}

WindowManager::~WindowManager()
{
    if (animation_player_ != nullptr) {
        animation_player_->stop();
        delete animation_player_;
        animation_player_ = nullptr;
    }

    delete audio_manager_;
    audio_manager_ = nullptr;

    delete device_visual_manager_;
    device_visual_manager_ = nullptr;

    delete device_system_;
    device_system_ = nullptr;

    delete dialogue_bubble_manager_;
    dialogue_bubble_manager_ = nullptr;

    if (state_machine_ != nullptr) {
        state_machine_->stop();
        delete state_machine_;
        state_machine_ = nullptr;
    }

    delete context_menu_;
    context_menu_ = nullptr;
    mute_action_ = nullptr;
    dialog_action_ = nullptr;
    quit_action_ = nullptr;

    delete drag_controller_;
    drag_controller_ = nullptr;
}

void WindowManager::show()
{
    window_.show();
    if (dialogue_bubble_manager_ != nullptr) {
        dialogue_bubble_manager_->update_dialogue_bubble_position();
    }
}

void WindowManager::on_left_click_action()
{
    if (is_place_device_animation_playing_) {
        cancel_pending_device_spawn_request();
    }

    trigger_interaction_action();
    if (dialogue_bubble_manager_ != nullptr) {
        dialogue_bubble_manager_->trigger_click_dialogue();
    }
}

void WindowManager::on_right_click_action(const QPoint& global_pos)
{
    show_context_menu(global_pos);
}

void WindowManager::trigger_interaction_action()
{
    if (state_machine_ == nullptr || is_click_animation_playing_) {
        return;
    }

    if (audio_manager_ != nullptr) {
        audio_manager_->play_event_sound("click_feedback");
    }
    play_click_animation();
}

void WindowManager::on_drag_started()
{
    if (is_place_device_animation_playing_) {
        cancel_pending_device_spawn_request();
    }

    if (dialogue_bubble_manager_ != nullptr) {
        dialogue_bubble_manager_->set_dragging(true);
    }

    if (is_click_animation_playing_) {
        return;
    }

    if (audio_manager_ != nullptr) {
        audio_manager_->play_event_sound("drag_start");
    }

    is_drag_animation_playing_ = true;
    play_drag_animation();
}

void WindowManager::on_drag_ended()
{
    if (dialogue_bubble_manager_ != nullptr) {
        dialogue_bubble_manager_->set_dragging(false);
    }

    is_drag_animation_playing_ = false;
    if (is_click_animation_playing_) {
        return;
    }

    if (state_machine_ != nullptr) {
        play_animation_for_state(state_machine_->current_state());
    }
}

void WindowManager::play_click_animation()
{
    if (animation_player_ == nullptr || state_machine_ == nullptr) {
        return;
    }

    const QString click_directory = assets_root_directory_ + "/Click";
    if (animation_player_->load_frames_from_directory(click_directory, "CLICK")) {
        is_click_animation_playing_ = true;
        state_machine_->force_idle_after_interaction(1500);
        animation_player_->start_one_shot_animation(90);
        return;
    }

    play_animation_for_state(state_machine_->current_state());
}

void WindowManager::play_drag_animation()
{
    if (animation_player_ == nullptr || is_click_animation_playing_) {
        return;
    }

    const QString drag_directory = assets_root_directory_ + "/Drag";
    if (animation_player_->load_frames_from_directory(drag_directory, "DRAG")) {
        animation_player_->start_idle_animation(90);
    }
}

void WindowManager::setup_context_menu()
{
    context_menu_ = new QMenu(&window_);
    mute_action_ = context_menu_->addAction(QString());
    dialog_action_ = context_menu_->addAction(QString());
    context_menu_->addSeparator();
    quit_action_ = context_menu_->addAction(QStringLiteral("退出"));

    QObject::connect(mute_action_, &QAction::triggered, &window_, [this]() {
        toggle_mute();
    });
    QObject::connect(dialog_action_, &QAction::triggered, &window_, [this]() {
        toggle_dialog_visibility();
    });
    QObject::connect(quit_action_, &QAction::triggered, &window_, [this]() {
        quit_application();
    });

    refresh_context_menu_labels();
}

void WindowManager::show_context_menu(const QPoint& global_pos)
{
    if (context_menu_ == nullptr) {
        return;
    }

    refresh_context_menu_labels();
    context_menu_->popup(global_pos);
}

void WindowManager::toggle_mute()
{
    if (audio_manager_ != nullptr) {
        if (!is_muted_) {
            audio_manager_->play_event_sound("menu_action");
            is_muted_ = true;
            audio_manager_->set_muted(true);
        } else {
            is_muted_ = false;
            audio_manager_->set_muted(false);
            audio_manager_->play_event_sound("menu_action");
        }
    } else {
        is_muted_ = !is_muted_;
    }
    refresh_context_menu_labels();
}

void WindowManager::toggle_dialog_visibility()
{
    is_dialog_visible_ = !is_dialog_visible_;
    if (dialogue_bubble_manager_ != nullptr) {
        dialogue_bubble_manager_->set_enabled(is_dialog_visible_);
    }
    if (audio_manager_ != nullptr) {
        audio_manager_->play_event_sound("menu_action");
    }
    refresh_context_menu_labels();
}

void WindowManager::quit_application()
{
    if (audio_manager_ != nullptr) {
        audio_manager_->play_event_sound("menu_action");
    }
    QCoreApplication::quit();
}

void WindowManager::refresh_context_menu_labels()
{
    if (mute_action_ != nullptr) {
        mute_action_->setText(is_muted_ ? QStringLiteral("取消静音") : QStringLiteral("静音"));
    }

    if (dialog_action_ != nullptr) {
        dialog_action_->setText(is_dialog_visible_ ? QStringLiteral("隐藏对话") : QStringLiteral("显示对话"));
    }
}

void WindowManager::setup_dialogue_system()
{
    dialogue_bubble_manager_ = new DialogueBubbleManager(&window_);
    dialogue_bubble_manager_->set_enabled(is_dialog_visible_);
    dialogue_bubble_manager_->set_behavior_state("idle");
    dialogue_bubble_manager_->load_dialogue_config(resolve_dialogue_config_path());
}

void WindowManager::setup_device_system()
{
    device_system_ = new DeviceSystem(&window_);
    device_system_->configure_idle_spawn(0.35, 5000, 30);
    device_system_->set_default_device_lifetime_ms(15000);
    device_system_->configure_device_interaction(5000, 250);
    device_visual_manager_ = new DeviceVisualManager(
        device_system_,
        resolve_devices_assets_root_directory(),
        &window_);

    QObject::connect(device_system_, &DeviceSystem::device_added, &window_, [this](const QString& device_id) {
        if (device_visual_manager_ != nullptr) {
            device_visual_manager_->sync_device(device_id);
        }
    });
    QObject::connect(device_system_, &DeviceSystem::device_state_changed, &window_, [this](const QString& device_id) {
        if (device_visual_manager_ != nullptr) {
            device_visual_manager_->sync_device(device_id);
        }
    });
    QObject::connect(device_system_, &DeviceSystem::device_updated, &window_, [this](const QString& device_id) {
        if (device_visual_manager_ != nullptr) {
            device_visual_manager_->sync_device(device_id);
        }
    });
    QObject::connect(device_system_, &DeviceSystem::device_removed, &window_, [this](const QString& device_id) {
        if (device_visual_manager_ != nullptr) {
            device_visual_manager_->remove_device_visual(device_id);
        }
    });
    QObject::connect(device_system_, &DeviceSystem::device_interaction_triggered, &window_, [this](const QString& device_id, const QPoint& global_click_pos) {
        if (device_visual_manager_ != nullptr) {
            device_visual_manager_->handle_device_interaction_triggered(device_id, global_click_pos);
        }
    });
    QObject::connect(device_visual_manager_, &DeviceVisualManager::device_animation_finished, &window_, [this](const QString& device_id) {
        if (device_system_ != nullptr) {
            device_system_->handle_device_animation_finished(device_id);
        }
    });
    QObject::connect(device_visual_manager_, &DeviceVisualManager::device_animation_started, &window_, [this](const QString&, Device::State state) {
        play_device_state_sound(state);
    });
    QObject::connect(device_visual_manager_, &DeviceVisualManager::device_clicked, &window_, [this](const QString& device_id, const QPoint& global_click_pos) {
        if (device_system_ != nullptr) {
            device_system_->handle_device_click(device_id, global_click_pos);
        }
    });

    device_update_timer_.setInterval(100);
    QObject::connect(&device_update_timer_, &QTimer::timeout, &window_, [this]() {
        if (device_system_ == nullptr) {
            return;
        }

        device_system_->update_devices(100);
    });
    device_update_timer_.start();
}

void WindowManager::play_device_state_sound(Device::State state)
{
    if (audio_manager_ == nullptr) {
        return;
    }

    switch (state) {
    case Device::State::Spawn:
        audio_manager_->play_event_sound("device_spawn");
        return;
    case Device::State::Idle:
        audio_manager_->play_event_sound("device_idle");
        return;
    case Device::State::Interact:
        audio_manager_->play_event_sound("device_interact");
        return;
    case Device::State::Disappear:
        audio_manager_->play_event_sound("device_disappear");
        return;
    }
}

void WindowManager::setup_idle_animation()
{
    animation_player_ = new AnimationPlayer();

    QObject::connect(animation_player_, &AnimationPlayer::frame_changed, &window_, [this](const QPixmap& frame) {
        if (frame.isNull()) {
            return;
        }

        sprite_label_->setPixmap(frame);
        sprite_label_->setGeometry(0, 0, frame.width(), frame.height());
        window_.setFixedSize(frame.size());
        if (dialogue_bubble_manager_ != nullptr) {
            dialogue_bubble_manager_->update_dialogue_bubble_position();
        }
    });

    QObject::connect(animation_player_, &AnimationPlayer::animation_finished, &window_, [this]() {
        if (is_click_animation_playing_) {
            is_click_animation_playing_ = false;
            if (is_drag_animation_playing_) {
                play_drag_animation();
                return;
            }

            if (state_machine_ != nullptr) {
                play_animation_for_state(state_machine_->current_state());
            }
            return;
        }

        if (!is_place_device_animation_playing_) {
            return;
        }

        is_place_device_animation_playing_ = false;
        finalize_pending_device_spawn_request();

        if (is_drag_animation_playing_) {
            play_drag_animation();
            return;
        }

        if (state_machine_ != nullptr) {
            play_animation_for_state(state_machine_->current_state());
        }
    });
}

void WindowManager::setup_behavior()
{
    state_machine_ = new PetStateMachine();
    current_walk_direction_ = state_machine_->current_walk_direction();
    QObject::connect(state_machine_, &PetStateMachine::state_changed, &window_, [this](PetStateMachine::State state) {
        if (dialogue_bubble_manager_ != nullptr) {
            dialogue_bubble_manager_->set_behavior_state(state == PetStateMachine::State::Walk ? "walk" : "idle");
        }
        if (audio_manager_ != nullptr &&
            state == PetStateMachine::State::Walk &&
            !is_place_device_animation_playing_ &&
            !is_drag_animation_playing_ &&
            (drag_controller_ == nullptr || !drag_controller_->is_dragging())) {
            audio_manager_->play_event_sound("walk");
        }
        if (state == PetStateMachine::State::Idle && handle_idle_device_spawn()) {
            return;
        }
        if (is_place_device_animation_playing_) {
            return;
        }
        play_animation_for_state(state);
    });
    QObject::connect(state_machine_, &PetStateMachine::walk_direction_changed, &window_, [this](PetStateMachine::WalkDirection direction) {
        current_walk_direction_ = direction;
        if (state_machine_ != nullptr && state_machine_->current_state() == PetStateMachine::State::Walk) {
            play_animation_for_state(PetStateMachine::State::Walk);
        }
    });
    QObject::connect(state_machine_, &PetStateMachine::move_step, &window_, [this](const QPoint& delta) {
        apply_walk_step(delta);
    });
    state_machine_->start();
}

void WindowManager::play_animation_for_state(PetStateMachine::State state)
{
    if (animation_player_ == nullptr ||
        is_click_animation_playing_ ||
        is_place_device_animation_playing_ ||
        is_drag_animation_playing_) {
        return;
    }

    QString directory_path;
    QString frame_prefix;
    int interval_ms = 150;

    if (state == PetStateMachine::State::Walk) {
        if (current_walk_direction_ == PetStateMachine::WalkDirection::Left) {
            directory_path = assets_root_directory_ + "/WalkLeft";
            frame_prefix = "WALK_LEFT";
        } else {
            directory_path = assets_root_directory_ + "/WalkRight";
            frame_prefix = "WALK_RIGHT";
        }
        interval_ms = 90;
    } else {
        directory_path = assets_root_directory_ + "/Idle";
        frame_prefix = "IDLE";
        interval_ms = 150;
    }

    if (animation_player_->load_frames_from_directory(directory_path, frame_prefix)) {
        animation_player_->start_idle_animation(interval_ms);
        return;
    }

    if (state == PetStateMachine::State::Walk) {
        if (animation_player_->load_frames_from_directory(assets_root_directory_ + "/Walk", "WALK")) {
            animation_player_->start_idle_animation(interval_ms);
        }
    }
}

void WindowManager::apply_walk_step(const QPoint& delta)
{
    if (is_click_animation_playing_ || is_place_device_animation_playing_) {
        return;
    }

    if (drag_controller_ != nullptr && drag_controller_->is_dragging()) {
        return;
    }

    QScreen* screen = QGuiApplication::primaryScreen();
    if (screen == nullptr) {
        window_.move(window_.pos() + delta);
        return;
    }

    const QRect area = screen->availableGeometry();
    QPoint next_position = window_.pos() + delta;

    if (next_position.x() < area.left()) {
        next_position.setX(area.left());
    }

    if (next_position.x() + window_.width() > area.right()) {
        next_position.setX(area.right() - window_.width());
    }

    if (next_position.y() < area.top()) {
        next_position.setY(area.top());
    }

    if (next_position.y() + window_.height() > area.bottom()) {
        next_position.setY(area.bottom() - window_.height());
    }

    window_.move(next_position);
    if (dialogue_bubble_manager_ != nullptr) {
        dialogue_bubble_manager_->update_dialogue_bubble_position();
    }
}

bool WindowManager::handle_idle_device_spawn()
{
    if (device_system_ == nullptr || has_pending_device_spawn_request_) {
        return false;
    }

    QScreen* screen = window_.screen();
    const QRect available_area = screen != nullptr
        ? screen->availableGeometry()
        : QRect(window_.pos(), window_.size());
    const QRect pet_geometry = window_.geometry();

    if (!device_system_->should_spawn_for_idle_now()) {
        return false;
    }

    pending_device_spawn_pet_geometry_ = pet_geometry;
    pending_device_spawn_available_area_ = available_area;
    has_pending_device_spawn_request_ = true;

    if (!play_place_device_animation()) {
        finalize_pending_device_spawn_request();
        return false;
    }

    return true;
}

bool WindowManager::play_place_device_animation()
{
    if (animation_player_ == nullptr) {
        return false;
    }

    const QString directory = assets_root_directory_ + "/PlaceDevice";
    if (!animation_player_->load_frames_from_directory(directory, "PLACE_DEVICE")) {
        return false;
    }

    if (audio_manager_ != nullptr) {
        audio_manager_->play_event_sound("device_place");
    }
    if (dialogue_bubble_manager_ != nullptr) {
        dialogue_bubble_manager_->trigger_place_device_dialogue();
    }

    is_place_device_animation_playing_ = true;
    animation_player_->start_one_shot_animation(90);
    return true;
}

void WindowManager::finalize_pending_device_spawn_request()
{
    if (!has_pending_device_spawn_request_ || device_system_ == nullptr) {
        has_pending_device_spawn_request_ = false;
        return;
    }

    device_system_->spawn_device_for_idle_request(
        pending_device_spawn_pet_geometry_,
        pending_device_spawn_available_area_);
    has_pending_device_spawn_request_ = false;
}

void WindowManager::cancel_pending_device_spawn_request()
{
    has_pending_device_spawn_request_ = false;
    is_place_device_animation_playing_ = false;
    if (animation_player_ != nullptr) {
        animation_player_->stop();
    }
}

QString WindowManager::resolve_assets_root_directory() const
{
    const QString default_root = QString::fromUtf8(PROJECT_ROOT_DIR) + "/assets/testCharacterPNG";
    if (QDir(default_root).exists()) {
        return default_root;
    }

    const QString app_directory = QCoreApplication::applicationDirPath();
    const QString fallback_one = QDir::cleanPath(app_directory + "/../assets/testCharacterPNG");
    if (QDir(fallback_one).exists()) {
        return fallback_one;
    }

    const QString fallback_two = QDir::cleanPath(app_directory + "/../../assets/testCharacterPNG");
    if (QDir(fallback_two).exists()) {
        return fallback_two;
    }

    return default_root;
}

QString WindowManager::resolve_devices_assets_root_directory() const
{
    const QString default_root = QString::fromUtf8(PROJECT_ROOT_DIR) + "/assets/devices";
    if (QDir(default_root).exists()) {
        return default_root;
    }

    const QString app_directory = QCoreApplication::applicationDirPath();
    const QString fallback_one = QDir::cleanPath(app_directory + "/../assets/devices");
    if (QDir(fallback_one).exists()) {
        return fallback_one;
    }

    const QString fallback_two = QDir::cleanPath(app_directory + "/../../assets/devices");
    if (QDir(fallback_two).exists()) {
        return fallback_two;
    }

    return default_root;
}

QString WindowManager::resolve_audio_root_directory() const
{
    const QString default_root = QString::fromUtf8(PROJECT_ROOT_DIR) + "/assets/audio";
    if (QDir(default_root).exists()) {
        return default_root;
    }

    const QString app_directory = QCoreApplication::applicationDirPath();
    const QString fallback_one = QDir::cleanPath(app_directory + "/../assets/audio");
    if (QDir(fallback_one).exists()) {
        return fallback_one;
    }

    const QString fallback_two = QDir::cleanPath(app_directory + "/../../assets/audio");
    if (QDir(fallback_two).exists()) {
        return fallback_two;
    }

    return default_root;
}

QString WindowManager::resolve_dialogue_config_path() const
{
    const QString default_path = QString::fromUtf8(PROJECT_ROOT_DIR) + "/docs/DIALOGUE_CONFIG.md";
    if (QFile::exists(default_path)) {
        return default_path;
    }

    const QString app_directory = QCoreApplication::applicationDirPath();
    const QString fallback_one = QDir::cleanPath(app_directory + "/../docs/DIALOGUE_CONFIG.md");
    if (QFile::exists(fallback_one)) {
        return fallback_one;
    }

    const QString fallback_two = QDir::cleanPath(app_directory + "/../../docs/DIALOGUE_CONFIG.md");
    if (QFile::exists(fallback_two)) {
        return fallback_two;
    }

    return default_path;
}
