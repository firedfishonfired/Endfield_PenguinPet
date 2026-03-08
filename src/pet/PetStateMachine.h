#ifndef PET_STATE_MACHINE_H
#define PET_STATE_MACHINE_H

#include <QObject>
#include <QPoint>
#include <QTimer>

class PetStateMachine : public QObject
{
    Q_OBJECT

public:
    enum class State {
        Idle,
        Walk
    };
    Q_ENUM(State)

    explicit PetStateMachine(QObject* parent = nullptr);

    void start();
    void stop();
    State current_state() const;
    void force_idle_after_interaction(int idle_duration_ms);

signals:
    void state_changed(PetStateMachine::State state);
    void move_step(const QPoint& delta);

private:
    void enter_idle_state();
    void enter_walk_state();
    void schedule_next_state_change(int min_ms, int max_ms);
    void on_walk_tick();

    State current_state_;
    QTimer state_timer_;
    QTimer walk_timer_;
    QPoint walk_delta_;
};

#endif // PET_STATE_MACHINE_H
