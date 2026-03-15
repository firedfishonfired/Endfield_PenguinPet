#ifndef DEVICE_VISUAL_MANAGER_H
#define DEVICE_VISUAL_MANAGER_H

#include <QHash>
#include <QObject>
#include <QString>

#include "device/Device.h"

class DeviceSystem;
class AnimationPlayer;
class QLabel;
class QWidget;

class DeviceVisualManager : public QObject
{
    Q_OBJECT

public:
    explicit DeviceVisualManager(DeviceSystem* device_system,
                                 const QString& devices_assets_root,
                                 QObject* parent = nullptr);
    ~DeviceVisualManager() override;

    void sync_device(const QString& device_id);
    void remove_device_visual(const QString& device_id);

signals:
    void device_animation_finished(const QString& device_id);

private:
    struct DeviceVisual {
        QWidget* window;
        QLabel* label;
        AnimationPlayer* animation_player;
    };

    void create_device_visual(Device* device);
    void play_animation_for_device(Device* device);
    QString state_directory_name(Device::State state) const;
    QString state_frame_prefix(Device::State state) const;
    bool is_one_shot_state(Device::State state) const;
    QString resolve_state_directory(Device* device, Device::State state) const;

    DeviceSystem* device_system_;
    QString devices_assets_root_;
    QHash<QString, DeviceVisual> device_visuals_;
};

#endif // DEVICE_VISUAL_MANAGER_H
