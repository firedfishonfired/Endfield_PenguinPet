#ifndef DEVICE_H
#define DEVICE_H

#include <QObject>
#include <QPoint>
#include <QString>

class Device : public QObject
{
    Q_OBJECT

public:
    enum class State {
        Spawn,
        Idle,
        Interact,
        Disappear
    };
    Q_ENUM(State)

    explicit Device(const QString& device_id,
                    const QString& device_type,
                    const QPoint& position,
                    int remaining_lifetime_ms,
                    QObject* parent = nullptr);

    QString device_id() const;
    QString device_type() const;
    QPoint position() const;
    State state() const;
    int remaining_lifetime_ms() const;
    bool is_lifetime_active() const;
    bool is_terminal_state() const;

    void set_position(const QPoint& position);
    void set_state(State state);
    void set_remaining_lifetime_ms(int remaining_lifetime_ms);

private:
    QString device_id_;
    QString device_type_;
    QPoint position_;
    State state_;
    int remaining_lifetime_ms_;
};

#endif // DEVICE_H
