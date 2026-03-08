#ifndef DRAG_CONTROLLER_H
#define DRAG_CONTROLLER_H

#include <QElapsedTimer>
#include <QObject>
#include <QPoint>

class QWidget;

class DragController : public QObject
{
    Q_OBJECT

public:
    explicit DragController(QWidget* target_window);
    bool is_dragging() const;

signals:
    void left_clicked();
    void right_clicked(const QPoint& global_pos);
    void drag_started();
    void drag_ended();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    QWidget* target_window_;
    bool is_dragging_;
    bool left_button_pressed_;
    QPoint drag_offset_;
    QPoint press_global_position_;
    QElapsedTimer press_timer_;
    qint64 last_click_timestamp_ms_;

    static constexpr int click_max_duration_ms_ = 180;
    static constexpr int click_max_distance_px_ = 6;
    static constexpr int click_cooldown_ms_ = 250;
};

#endif // DRAG_CONTROLLER_H
