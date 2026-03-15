#ifndef DEVICE_SYSTEM_H
#define DEVICE_SYSTEM_H

#include <QObject>
#include <QElapsedTimer>
#include <QHash>
#include <QList>
#include <QPoint>
#include <QRect>
#include <QSize>
#include <QString>

#include "device/Device.h"

class DeviceSystem : public QObject
{
    Q_OBJECT

public:
    explicit DeviceSystem(QObject* parent = nullptr);
    ~DeviceSystem() override;

    QString create_device(const QString& device_type,
                          const QPoint& position,
                          int initial_lifetime_ms);
    bool remove_device(const QString& device_id);
    Device* find_device(const QString& device_id) const;
    QList<Device*> devices() const;
    void clear();
    void configure_idle_spawn(double probability, int cooldown_ms, int max_active_devices);
    QString try_spawn_device_for_idle(const QRect& pet_geometry, const QRect& available_area);
    bool should_spawn_for_idle_now();
    QString spawn_device_for_idle_request(const QRect& pet_geometry, const QRect& available_area);
    void update_devices(int delta_ms);
    void set_default_device_lifetime_ms(int lifetime_ms);
    void configure_device_interaction(int lifetime_bonus_ms, int click_cooldown_ms);
    bool transition_device_to_idle(const QString& device_id);
    bool transition_device_to_interact(const QString& device_id);
    bool transition_device_to_disappear(const QString& device_id);
    bool handle_device_animation_finished(const QString& device_id);
    bool handle_device_click(const QString& device_id, const QPoint& global_click_pos = QPoint());

signals:
    void device_added(const QString& device_id);
    void device_spawned(const QString& device_id);
    void device_state_changed(const QString& device_id);
    void device_expired(const QString& device_id);
    void device_interaction_triggered(const QString& device_id, const QPoint& global_click_pos);
    void device_updated(const QString& device_id);
    void device_removed(const QString& device_id);

private:
    QString generate_device_id();
    bool can_spawn_for_idle() const;
    QPoint compute_idle_spawn_position(const QRect& pet_geometry, const QRect& available_area) const;
    bool set_device_state(Device* device, Device::State state);

    QHash<QString, Device*> devices_;
    int next_device_index_;
    double idle_spawn_probability_;
    int idle_spawn_cooldown_ms_;
    int max_active_devices_;
    int default_device_lifetime_ms_;
    int interaction_lifetime_bonus_ms_;
    int interaction_click_cooldown_ms_;
    QString default_device_type_;
    QSize default_device_size_;
    QElapsedTimer last_spawn_timer_;
};

#endif // DEVICE_SYSTEM_H
