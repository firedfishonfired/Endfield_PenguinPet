#include "pet/PetStateMachine.h"

#include <QRandomGenerator>

PetStateMachine::PetStateMachine(QObject* parent)
    : QObject(parent),
      current_state_(State::Idle),
      current_walk_direction_(WalkDirection::Right),
      walk_delta_(2, 0)
{
    connect(&state_timer_, &QTimer::timeout, this, [this]() {
        if (current_state_ == State::Idle) {
            enter_walk_state();
            return;
        }

        enter_idle_state();
    });

    connect(&walk_timer_, &QTimer::timeout, this, [this]() {
        on_walk_tick();
    });
}

void PetStateMachine::start()
{
    enter_idle_state();
}

void PetStateMachine::stop()
{
    state_timer_.stop();
    walk_timer_.stop();
}

PetStateMachine::State PetStateMachine::current_state() const
{
    return current_state_;
}

PetStateMachine::WalkDirection PetStateMachine::current_walk_direction() const
{
    return current_walk_direction_;
}

void PetStateMachine::force_idle_after_interaction(int idle_duration_ms)
{
    current_state_ = State::Idle;
    walk_timer_.stop();
    state_timer_.stop();
    emit state_changed(current_state_);
    state_timer_.start(idle_duration_ms);
}

void PetStateMachine::enter_idle_state()
{
    current_state_ = State::Idle;
    walk_timer_.stop();
    emit state_changed(current_state_);
    schedule_next_state_change(1500, 3200);
}

void PetStateMachine::enter_walk_state()
{
    current_state_ = State::Walk;

    const int direction = QRandomGenerator::global()->bounded(2) == 0 ? -1 : 1;
    const int speed = QRandomGenerator::global()->bounded(2, 5);
    current_walk_direction_ = direction < 0 ? WalkDirection::Left : WalkDirection::Right;
    walk_delta_ = QPoint(direction * speed, 0);

    emit walk_direction_changed(current_walk_direction_);
    emit state_changed(current_state_);
    walk_timer_.start(33);
    schedule_next_state_change(1000, 2200);
}

void PetStateMachine::schedule_next_state_change(int min_ms, int max_ms)
{
    const int duration_ms = QRandomGenerator::global()->bounded(min_ms, max_ms + 1);
    state_timer_.start(duration_ms);
}

void PetStateMachine::on_walk_tick()
{
    emit move_step(walk_delta_);
}
