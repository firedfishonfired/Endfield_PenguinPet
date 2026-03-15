#ifndef DEVICE_SYSTEM_H
#define DEVICE_SYSTEM_H

#include <QObject>
#include <QHash>
#include <QList>
#include <QPoint>
#include <QString>

class Device;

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

signals:
    void device_added(const QString& device_id);
    void device_updated(const QString& device_id);
    void device_removed(const QString& device_id);

private:
    QString generate_device_id();

    QHash<QString, Device*> devices_;
    int next_device_index_;
};

#endif // DEVICE_SYSTEM_H
