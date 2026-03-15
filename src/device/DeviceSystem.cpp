#include "device/DeviceSystem.h"

#include "device/Device.h"

DeviceSystem::DeviceSystem(QObject* parent)
    : QObject(parent),
      next_device_index_(1)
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
