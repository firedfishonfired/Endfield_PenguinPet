#include "render/DeviceVisualManager.h"

#include <QDir>
#include <QLabel>
#include <QWidget>

#include "device/Device.h"
#include "device/DeviceSystem.h"
#include "render/AnimationPlayer.h"

DeviceVisualManager::DeviceVisualManager(DeviceSystem* device_system,
                                         const QString& devices_assets_root,
                                         QObject* parent)
    : QObject(parent),
      device_system_(device_system),
      devices_assets_root_(devices_assets_root)
{
}

DeviceVisualManager::~DeviceVisualManager()
{
    const QList<QString> device_ids = device_visuals_.keys();
    for (const QString& device_id : device_ids) {
        remove_device_visual(device_id);
    }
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

    play_animation_for_device(device);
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

void DeviceVisualManager::create_device_visual(Device* device)
{
    QWidget* window = new QWidget();
    window->setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    window->setAttribute(Qt::WA_TranslucentBackground, true);
    window->setAttribute(Qt::WA_NoSystemBackground, true);
    window->setAutoFillBackground(false);

    QLabel* label = new QLabel(window);
    label->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    label->setAlignment(Qt::AlignCenter);

    AnimationPlayer* animation_player = new AnimationPlayer(window);
    connect(animation_player, &AnimationPlayer::frame_changed, window, [window, label, device](const QPixmap& frame) {
        if (frame.isNull()) {
            return;
        }

        label->setPixmap(frame);
        label->setGeometry(0, 0, frame.width(), frame.height());
        window->setFixedSize(frame.size());
        const QPoint grounded_position = device->position();
        window->move(grounded_position.x(), grounded_position.y() - frame.height() + 1);
        window->show();
    });
    connect(animation_player, &AnimationPlayer::animation_finished, window, [this, device]() {
        emit device_animation_finished(device->device_id());
    });

    device_visuals_.insert(device->device_id(), { window, label, animation_player });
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
        return;
    }

    visual.animation_player->start_idle_animation(120);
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
