#include "device/DeviceSystem.h"

#include <QRandomGenerator>

#include "device/Device.h"

DeviceSystem::DeviceSystem(QObject* parent)
    : QObject(parent),
      next_device_index_(1),
      idle_spawn_probability_(0.35),
      idle_spawn_cooldown_ms_(5000),
      max_active_devices_(30),
      default_device_lifetime_ms_(15000),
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
    if (!can_spawn_for_idle()) {
        return QString();
    }

    const double roll = QRandomGenerator::global()->generateDouble();
    if (roll > idle_spawn_probability_) {
        return QString();
    }

    const QPoint spawn_position = compute_idle_spawn_position(pet_geometry, available_area);
    const QString device_id = create_device(default_device_type_, spawn_position, default_device_lifetime_ms_);
    last_spawn_timer_.restart();
    emit device_spawned(device_id);
    return device_id;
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
    const int spacing = 12;
    const int vertical_offset = qMax(0, (pet_geometry.height() - default_device_size_.height()) / 2);

    QPoint right_position(
        pet_geometry.right() + spacing,
        pet_geometry.top() + vertical_offset);
    QRect right_rect(right_position, default_device_size_);
    if (available_area.contains(right_rect)) {
        return right_position;
    }

    QPoint left_position(
        pet_geometry.left() - default_device_size_.width() - spacing,
        pet_geometry.top() + vertical_offset);
    QRect left_rect(left_position, default_device_size_);
    if (available_area.contains(left_rect)) {
        return left_position;
    }

    const int clamped_x = qBound(
        available_area.left(),
        right_position.x(),
        available_area.right() - default_device_size_.width());
    const int clamped_y = qBound(
        available_area.top(),
        pet_geometry.top() + vertical_offset,
        available_area.bottom() - default_device_size_.height());
    return QPoint(clamped_x, clamped_y);
}
