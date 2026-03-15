#include "device/DeviceSystem.h"

#include <QDateTime>
#include <QRandomGenerator>

#include "device/Device.h"

DeviceSystem::DeviceSystem(QObject* parent)
    : QObject(parent),
      next_device_index_(1),
      idle_spawn_probability_(0.35),
      idle_spawn_cooldown_ms_(5000),
      max_active_devices_(30),
      default_device_lifetime_ms_(15000),
      interaction_lifetime_bonus_ms_(5000),
      interaction_click_cooldown_ms_(250),
      default_device_type_(QStringLiteral("default_device")),
      default_device_size_(72, 72)
{
}

DeviceSystem::~DeviceSystem()
{
    clear();
}

QString DeviceSystem::create_device(const QString& device_type,
                                    const QPoint& position,
                                    int initial_lifetime_ms)
{
    const QString device_id = generate_device_id();
    Device* device = new Device(device_id, device_type, position, initial_lifetime_ms, this);
    devices_.insert(device_id, device);
    emit device_added(device_id);
    emit device_state_changed(device_id);
    return device_id;
}

bool DeviceSystem::remove_device(const QString& device_id)
{
    Device* device = devices_.take(device_id);
    if (device == nullptr) {
        return false;
    }

    emit device_removed(device_id);
    delete device;
    return true;
}

Device* DeviceSystem::find_device(const QString& device_id) const
{
    return devices_.value(device_id, nullptr);
}

QList<Device*> DeviceSystem::devices() const
{
    return devices_.values();
}

void DeviceSystem::configure_idle_spawn(double probability, int cooldown_ms, int max_active_devices)
{
    idle_spawn_probability_ = qBound(0.0, probability, 1.0);
    idle_spawn_cooldown_ms_ = qMax(0, cooldown_ms);
    max_active_devices_ = qMax(0, max_active_devices);
}

QString DeviceSystem::try_spawn_device_for_idle(const QRect& pet_geometry, const QRect& available_area)
{
    if (!should_spawn_for_idle_now()) {
        return QString();
    }

    return spawn_device_for_idle_request(pet_geometry, available_area);
}

bool DeviceSystem::should_spawn_for_idle_now()
{
    if (!can_spawn_for_idle()) {
        return false;
    }

    const double roll = QRandomGenerator::global()->generateDouble();
    return roll <= idle_spawn_probability_;
}

QString DeviceSystem::spawn_device_for_idle_request(const QRect& pet_geometry, const QRect& available_area)
{
    if (!can_spawn_for_idle()) {
        return QString();
    }

    const QPoint spawn_position = compute_idle_spawn_position(pet_geometry, available_area);
    const QString device_id = create_device(default_device_type_, spawn_position, default_device_lifetime_ms_);
    last_spawn_timer_.restart();
    emit device_spawned(device_id);
    return device_id;
}

void DeviceSystem::update_devices(int delta_ms)
{
    const QList<Device*> active_devices = devices();
    const int safe_delta_ms = qMax(0, delta_ms);

    for (Device* device : active_devices) {
        if (device == nullptr) {
            continue;
        }

        if (device->state() == Device::State::Spawn ||
            device->state() == Device::State::Disappear) {
            continue;
        }

        if (!device->is_lifetime_active()) {
            continue;
        }

        const int remaining_lifetime_ms = qMax(0, device->remaining_lifetime_ms() - safe_delta_ms);
        if (remaining_lifetime_ms != device->remaining_lifetime_ms()) {
            device->set_remaining_lifetime_ms(remaining_lifetime_ms);
            emit device_updated(device->device_id());
        }

        if (remaining_lifetime_ms <= 0) {
            transition_device_to_disappear(device->device_id());
        }
    }
}

void DeviceSystem::set_default_device_lifetime_ms(int lifetime_ms)
{
    default_device_lifetime_ms_ = qMax(0, lifetime_ms);
}

void DeviceSystem::configure_device_interaction(int lifetime_bonus_ms, int click_cooldown_ms)
{
    interaction_lifetime_bonus_ms_ = qMax(0, lifetime_bonus_ms);
    interaction_click_cooldown_ms_ = qMax(0, click_cooldown_ms);
}

bool DeviceSystem::transition_device_to_idle(const QString& device_id)
{
    Device* device = find_device(device_id);
    if (device == nullptr ||
        (device->state() != Device::State::Spawn && device->state() != Device::State::Interact)) {
        return false;
    }

    return set_device_state(device, Device::State::Idle);
}

bool DeviceSystem::transition_device_to_interact(const QString& device_id)
{
    Device* device = find_device(device_id);
    if (device == nullptr || device->state() != Device::State::Idle) {
        return false;
    }

    return set_device_state(device, Device::State::Interact);
}

bool DeviceSystem::transition_device_to_disappear(const QString& device_id)
{
    Device* device = find_device(device_id);
    if (device == nullptr || device->is_terminal_state()) {
        return false;
    }

    const bool changed = set_device_state(device, Device::State::Disappear);
    if (changed) {
        emit device_expired(device_id);
    }
    return changed;
}

bool DeviceSystem::handle_device_animation_finished(const QString& device_id)
{
    Device* device = find_device(device_id);
    if (device == nullptr) {
        return false;
    }

    if (device->state() == Device::State::Spawn) {
        return transition_device_to_idle(device_id);
    }

    if (device->state() == Device::State::Interact) {
        return transition_device_to_idle(device_id);
    }

    if (device->state() == Device::State::Disappear) {
        return remove_device(device_id);
    }

    return false;
}

bool DeviceSystem::handle_device_click(const QString& device_id, const QPoint& global_click_pos)
{
    Device* device = find_device(device_id);
    if (device == nullptr || device->state() != Device::State::Idle) {
        return false;
    }

    const qint64 now_ms = QDateTime::currentMSecsSinceEpoch();
    if (device->last_interaction_timestamp_ms() > 0 &&
        (now_ms - device->last_interaction_timestamp_ms()) < interaction_click_cooldown_ms_) {
        return false;
    }

    device->set_last_interaction_timestamp_ms(now_ms);
    device->set_remaining_lifetime_ms(device->remaining_lifetime_ms() + interaction_lifetime_bonus_ms_);
    emit device_updated(device_id);
    const bool changed = transition_device_to_interact(device_id);
    if (changed) {
        emit device_interaction_triggered(device_id, global_click_pos);
    }
    return changed;
}

void DeviceSystem::clear()
{
    const QList<QString> device_ids = devices_.keys();
    for (const QString& device_id : device_ids) {
        remove_device(device_id);
    }
}

QString DeviceSystem::generate_device_id()
{
    return QStringLiteral("device_%1").arg(next_device_index_++);
}

bool DeviceSystem::can_spawn_for_idle() const
{
    if (max_active_devices_ == 0) {
        return false;
    }

    if (devices_.size() >= max_active_devices_) {
        return false;
    }

    if (last_spawn_timer_.isValid() && last_spawn_timer_.elapsed() < idle_spawn_cooldown_ms_) {
        return false;
    }

    return true;
}

QPoint DeviceSystem::compute_idle_spawn_position(const QRect& pet_geometry, const QRect& available_area) const
{
    const int spacing = 4;
    const int grounded_y = qBound(
        available_area.top() + default_device_size_.height() - 1,
        pet_geometry.bottom(),
        available_area.bottom());
    const int grounded_top = grounded_y - default_device_size_.height() + 1;

    QPoint right_position(
        pet_geometry.right() + 1 + spacing,
        grounded_y);
    QRect right_rect(QPoint(right_position.x(), grounded_top), default_device_size_);
    if (available_area.contains(right_rect)) {
        return right_position;
    }

    QPoint left_position(
        pet_geometry.left() - default_device_size_.width() - spacing,
        grounded_y);
    QRect left_rect(QPoint(left_position.x(), grounded_top), default_device_size_);
    if (available_area.contains(left_rect)) {
        return left_position;
    }

    const int clamped_x = qBound(
        available_area.left(),
        right_position.x(),
        available_area.right() - default_device_size_.width());
    return QPoint(clamped_x, grounded_y);
}

bool DeviceSystem::set_device_state(Device* device, Device::State state)
{
    if (device == nullptr || device->state() == state) {
        return false;
    }

    device->set_state(state);
    emit device_state_changed(device->device_id());
    emit device_updated(device->device_id());
    return true;
}
