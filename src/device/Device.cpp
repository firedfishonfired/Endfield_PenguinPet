#include "device/Device.h"

Device::Device(const QString& device_id,
               const QString& device_type,
               const QPoint& position,
               int remaining_lifetime_ms,
               QObject* parent)
    : QObject(parent),
      device_id_(device_id),
      device_type_(device_type),
      position_(position),
      state_(State::Spawn),
      remaining_lifetime_ms_(remaining_lifetime_ms),
      last_interaction_timestamp_ms_(0)
{
}

QString Device::device_id() const
{
    return device_id_;
}

QString Device::device_type() const
{
    return device_type_;
}

QPoint Device::position() const
{
    return position_;
}

Device::State Device::state() const
{
    return state_;
}

int Device::remaining_lifetime_ms() const
{
    return remaining_lifetime_ms_;
}

bool Device::is_lifetime_active() const
{
    return state_ == State::Idle || state_ == State::Interact;
}

bool Device::is_terminal_state() const
{
    return state_ == State::Disappear;
}

qint64 Device::last_interaction_timestamp_ms() const
{
    return last_interaction_timestamp_ms_;
}

void Device::set_position(const QPoint& position)
{
    position_ = position;
}

void Device::set_state(State state)
{
    state_ = state;
}

void Device::set_remaining_lifetime_ms(int remaining_lifetime_ms)
{
    remaining_lifetime_ms_ = remaining_lifetime_ms;
}

void Device::set_last_interaction_timestamp_ms(qint64 timestamp_ms)
{
    last_interaction_timestamp_ms_ = timestamp_ms;
}
