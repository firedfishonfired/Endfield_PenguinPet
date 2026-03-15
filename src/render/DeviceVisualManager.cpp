#include "render/DeviceVisualManager.h"

#include <QDir>
#include <QEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QWidget>

#include "device/Device.h"
#include "device/DeviceSystem.h"
#include "render/AnimationPlayer.h"
#include "render/DeviceLifeRingWidget.h"
#include "render/LikeParticleOverlay.h"

DeviceVisualManager::DeviceVisualManager(DeviceSystem* device_system,
                                         const QString& devices_assets_root,
                                         QObject* parent)
    : QObject(parent),
      device_system_(device_system),
      devices_assets_root_(devices_assets_root),
      particle_overlay_(new LikeParticleOverlay(
          QDir(devices_assets_root_).filePath("ui/like_particle/like.png")))
{
}

DeviceVisualManager::~DeviceVisualManager()
{
    const QList<QString> device_ids = device_visuals_.keys();
    for (const QString& device_id : device_ids) {
        remove_device_visual(device_id);
    }

    delete particle_overlay_;
    particle_overlay_ = nullptr;
}

void DeviceVisualManager::sync_device(const QString& device_id)
{
    if (device_system_ == nullptr) {
        return;
    }

    Device* device = device_system_->find_device(device_id);
    if (device == nullptr) {
        remove_device_visual(device_id);
        return;
    }

    if (!device_visuals_.contains(device_id)) {
        create_device_visual(device);
    }

    update_device_life_counter(device);
    update_device_window_position(device);

    DeviceVisual visual = device_visuals_.value(device_id);
    if (visual.rendered_state != device->state()) {
        play_animation_for_device(device);
    }
}

void DeviceVisualManager::remove_device_visual(const QString& device_id)
{
    if (!device_visuals_.contains(device_id)) {
        return;
    }

    DeviceVisual visual = device_visuals_.take(device_id);
    if (visual.animation_player != nullptr) {
        visual.animation_player->stop();
        delete visual.animation_player;
    }
    delete visual.window;
}

void DeviceVisualManager::handle_device_interaction_triggered(const QString& device_id, const QPoint& global_click_pos)
{
    sync_device(device_id);
    show_click_feedback(device_id, global_click_pos);
}

void DeviceVisualManager::create_device_visual(Device* device)
{
    const QString ring_path = QDir(devices_assets_root_).filePath("ui/life_ring/Ring.png");
    const QPixmap ring_pixmap(ring_path);
    const int ring_offset_y = 220;
    const int ring_width = 220;
    const int ring_height = 60;
    const int life_font_size = 16;
    const int life_text_offset_x = 8;
    const int life_text_offset_y = 0;

    QWidget* window = new QWidget();
    window->setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    window->setAttribute(Qt::WA_TranslucentBackground, true);
    window->setAttribute(Qt::WA_NoSystemBackground, true);
    window->setAutoFillBackground(false);
    window->setProperty("device_id", device->device_id());

    QLabel* label = new QLabel(window);
    label->setAlignment(Qt::AlignCenter);
    label->setAttribute(Qt::WA_TransparentForMouseEvents, true);

    DeviceLifeRingWidget* life_ring_widget = new DeviceLifeRingWidget(window);
    life_ring_widget->set_ring_pixmap(ring_pixmap);
    life_ring_widget->set_text_layout(life_font_size, life_text_offset_x, life_text_offset_y);

    AnimationPlayer* animation_player = new AnimationPlayer(window);
    connect(animation_player, &AnimationPlayer::frame_changed, window, [window, label, life_ring_widget, device](const QPixmap& frame) {
        if (frame.isNull()) {
            return;
        }

        label->setPixmap(frame);
        label->setGeometry(0, 0, frame.width(), frame.height());
        window->setFixedSize(frame.size());
        const int ring_x = qMax(0, (frame.width() - ring_width) / 2);
        const int ring_y = qMax(0, (frame.height() * 56 / 100) - (ring_height / 2) + ring_offset_y);
        life_ring_widget->setGeometry(ring_x, ring_y, ring_width, ring_height);
        const QPoint grounded_position = device->position();
        window->move(grounded_position.x(), grounded_position.y() - frame.height() + 1);
        window->show();
    });
    connect(animation_player, &AnimationPlayer::animation_finished, window, [this, device]() {
        emit device_animation_finished(device->device_id());
    });
    window->installEventFilter(this);

    device_visuals_.insert(device->device_id(), { window, label, life_ring_widget, animation_player, static_cast<Device::State>(-1) });
}

void DeviceVisualManager::play_animation_for_device(Device* device)
{
    if (device == nullptr || !device_visuals_.contains(device->device_id())) {
        return;
    }

    DeviceVisual visual = device_visuals_.value(device->device_id());
    if (visual.window == nullptr || visual.animation_player == nullptr) {
        return;
    }

    visual.rendered_state = device->state();
    device_visuals_.insert(device->device_id(), visual);

    const QString directory = resolve_state_directory(device, device->state());
    const QString prefix = state_frame_prefix(device->state());
    const bool loaded = visual.animation_player->load_frames_from_directory(directory, prefix);
    if (!loaded) {
        if (device->state() == Device::State::Spawn || device->state() == Device::State::Disappear) {
            emit device_animation_finished(device->device_id());
            return;
        }

        const QString idle_directory = resolve_state_directory(device, Device::State::Idle);
        if (!visual.animation_player->load_frames_from_directory(idle_directory, state_frame_prefix(Device::State::Idle))) {
            visual.window->hide();
            return;
        }
        visual.animation_player->start_idle_animation(120);
        return;
    }

    if (is_one_shot_state(device->state())) {
        visual.animation_player->start_one_shot_animation(90);
        emit device_animation_started(device->device_id(), device->state());
        return;
    }

    visual.animation_player->start_idle_animation(120);
    emit device_animation_started(device->device_id(), device->state());
}

void DeviceVisualManager::update_device_life_counter(Device* device)
{
    if (device == nullptr || !device_visuals_.contains(device->device_id())) {
        return;
    }

    DeviceVisual visual = device_visuals_.value(device->device_id());
    if (visual.life_ring_widget == nullptr) {
        return;
    }

    if (device->state() == Device::State::Disappear) {
        visual.life_ring_widget->hide();
        return;
    }

    visual.life_ring_widget->set_life_value(compute_life_value(device->remaining_lifetime_ms()));
    visual.life_ring_widget->show();
}

void DeviceVisualManager::update_device_window_position(Device* device)
{
    if (device == nullptr || !device_visuals_.contains(device->device_id())) {
        return;
    }

    DeviceVisual visual = device_visuals_.value(device->device_id());
    if (visual.window == nullptr || visual.animation_label == nullptr) {
        return;
    }

    const QPixmap pixmap = visual.animation_label->pixmap();
    if (pixmap.isNull()) {
        return;
    }

    const QPoint grounded_position = device->position();
    visual.window->move(grounded_position.x(), grounded_position.y() - pixmap.height() + 1);
}

int DeviceVisualManager::compute_life_value(int remaining_lifetime_ms) const
{
    if (remaining_lifetime_ms <= 0) {
        return 0;
    }

    return qMax(1, (remaining_lifetime_ms + 4999) / 5000);
}

void DeviceVisualManager::show_click_feedback(const QString& device_id, const QPoint& global_click_pos)
{
    if (particle_overlay_ == nullptr) {
        return;
    }

    QPoint effect_pos = global_click_pos;
    if (effect_pos.isNull() && device_visuals_.contains(device_id)) {
        DeviceVisual visual = device_visuals_.value(device_id);
        if (visual.window != nullptr) {
            effect_pos = visual.window->frameGeometry().center();
        }
    }

    particle_overlay_->play(effect_pos);
}

QString DeviceVisualManager::state_directory_name(Device::State state) const
{
    switch (state) {
    case Device::State::Spawn:
        return QStringLiteral("Spawn");
    case Device::State::Idle:
        return QStringLiteral("Idle");
    case Device::State::Interact:
        return QStringLiteral("Interact");
    case Device::State::Disappear:
        return QStringLiteral("Disappear");
    }

    return QStringLiteral("Idle");
}

QString DeviceVisualManager::state_frame_prefix(Device::State state) const
{
    switch (state) {
    case Device::State::Spawn:
        return QStringLiteral("SPAWN");
    case Device::State::Idle:
        return QStringLiteral("IDLE");
    case Device::State::Interact:
        return QStringLiteral("INTERACT");
    case Device::State::Disappear:
        return QStringLiteral("DISAPPEAR");
    }

    return QStringLiteral("IDLE");
}

bool DeviceVisualManager::is_one_shot_state(Device::State state) const
{
    return state == Device::State::Spawn ||
           state == Device::State::Interact ||
           state == Device::State::Disappear;
}

QString DeviceVisualManager::resolve_state_directory(Device* device, Device::State state) const
{
    return QDir(devices_assets_root_).filePath(
        device->device_type() + "/" + state_directory_name(state));
}

bool DeviceVisualManager::eventFilter(QObject* watched, QEvent* event)
{
    QWidget* device_window = qobject_cast<QWidget*>(watched);
    if (device_window == nullptr) {
        return QObject::eventFilter(watched, event);
    }

    if (event->type() == QEvent::MouseButtonRelease) {
        QMouseEvent* mouse_event = static_cast<QMouseEvent*>(event);
        if (mouse_event->button() == Qt::LeftButton) {
            const QString device_id = device_window->property("device_id").toString();
            if (!device_id.isEmpty()) {
                emit device_clicked(device_id, mouse_event->globalPosition().toPoint());
                return true;
            }
        }
    }

    return QObject::eventFilter(watched, event);
}
