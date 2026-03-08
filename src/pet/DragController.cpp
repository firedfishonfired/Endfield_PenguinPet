#include "DragController.h"

#include <QDateTime>
#include <QEvent>
#include <QMouseEvent>
#include <QWidget>

DragController::DragController(QWidget* target_window)
    : target_window_(target_window),
      is_dragging_(false),
      left_button_pressed_(false),
      drag_offset_(0, 0),
      press_global_position_(0, 0),
      last_click_timestamp_ms_(0)
{
    if (target_window_ != nullptr) {
        target_window_->installEventFilter(this);
    }
}

bool DragController::is_dragging() const
{
    return is_dragging_;
}

bool DragController::eventFilter(QObject* watched, QEvent* event)
{
    if (watched != target_window_ || target_window_ == nullptr) {
        return QObject::eventFilter(watched, event);
    }

    if (event->type() == QEvent::MouseButtonPress) {
        QMouseEvent* mouse_event = static_cast<QMouseEvent*>(event);
        if (mouse_event->button() == Qt::LeftButton) {
            left_button_pressed_ = true;
            is_dragging_ = false;
            press_global_position_ = mouse_event->globalPosition().toPoint();
            drag_offset_ = mouse_event->globalPosition().toPoint() - target_window_->frameGeometry().topLeft();
            press_timer_.restart();
            return true;
        }

        if (mouse_event->button() == Qt::RightButton) {
            return true;
        }
    }

    if (event->type() == QEvent::MouseMove) {
        QMouseEvent* mouse_event = static_cast<QMouseEvent*>(event);
        if (left_button_pressed_ && (mouse_event->buttons() & Qt::LeftButton)) {
            const int move_distance = (mouse_event->globalPosition().toPoint() - press_global_position_).manhattanLength();
            if (move_distance > click_max_distance_px_) {
                if (!is_dragging_) {
                    is_dragging_ = true;
                    emit drag_started();
                }
            }

        }

        if (is_dragging_ && left_button_pressed_ && (mouse_event->buttons() & Qt::LeftButton)) {
            target_window_->move(mouse_event->globalPosition().toPoint() - drag_offset_);
            return true;
        }
    }

    if (event->type() == QEvent::MouseButtonRelease) {
        QMouseEvent* mouse_event = static_cast<QMouseEvent*>(event);
        if (mouse_event->button() == Qt::RightButton) {
            emit right_clicked(mouse_event->globalPosition().toPoint());
            return true;
        }

        if (mouse_event->button() == Qt::LeftButton && left_button_pressed_) {
            const bool was_dragging = is_dragging_;
            const QPoint release_position = mouse_event->globalPosition().toPoint();
            const int move_distance = (release_position - press_global_position_).manhattanLength();
            const qint64 now_ms = QDateTime::currentMSecsSinceEpoch();
            const bool is_click = !is_dragging_ &&
                                  press_timer_.isValid() &&
                                  press_timer_.elapsed() <= click_max_duration_ms_ &&
                                  move_distance <= click_max_distance_px_ &&
                                  (now_ms - last_click_timestamp_ms_) >= click_cooldown_ms_;

            if (is_click) {
                last_click_timestamp_ms_ = now_ms;
                emit left_clicked();
            }

            is_dragging_ = false;
            left_button_pressed_ = false;
            if (was_dragging) {
                emit drag_ended();
            }
            return true;
        }
    }

    return QObject::eventFilter(watched, event);
}
