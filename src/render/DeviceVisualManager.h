#ifndef DEVICE_VISUAL_MANAGER_H
#define DEVICE_VISUAL_MANAGER_H

#include <QHash>
#include <QObject>
#include <QString>

#include "device/Device.h"

class DeviceSystem;
class AnimationPlayer;
class DeviceLifeRingWidget;
class LikeParticleOverlay;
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
    void handle_device_interaction_triggered(const QString& device_id, const QPoint& global_click_pos);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

signals:
    void device_clicked(const QString& device_id, const QPoint& global_click_pos);
    void device_animation_finished(const QString& device_id);
    void device_animation_started(const QString& device_id, Device::State state);

private:
    struct DeviceVisual {
        QWidget* window;
        QLabel* animation_label;
        DeviceLifeRingWidget* life_ring_widget;
        AnimationPlayer* animation_player;
        Device::State rendered_state;
    };

    void create_device_visual(Device* device);
    void play_animation_for_device(Device* device);
    void update_device_life_counter(Device* device);
    void update_device_window_position(Device* device);
    int compute_life_value(int remaining_lifetime_ms) const;
    void show_click_feedback(const QString& device_id, const QPoint& global_click_pos);
    QString state_directory_name(Device::State state) const;
    QString state_frame_prefix(Device::State state) const;
    bool is_one_shot_state(Device::State state) const;
    QString resolve_state_directory(Device* device, Device::State state) const;

    DeviceSystem* device_system_;
    QString devices_assets_root_;
    QHash<QString, DeviceVisual> device_visuals_;
    LikeParticleOverlay* particle_overlay_;
};

#endif // DEVICE_VISUAL_MANAGER_H
