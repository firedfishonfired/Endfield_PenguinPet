#include "DragController.h"

#include <QEvent>
#include <QMouseEvent>
#include <QWidget>

DragController::DragController(QWidget* target_window)
    : target_window_(target_window),
      is_dragging_(false),
      drag_offset_(0, 0)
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
            is_dragging_ = true;
            drag_offset_ = mouse_event->globalPosition().toPoint() - target_window_->frameGeometry().topLeft();
            return true;
        }
    }

    if (event->type() == QEvent::MouseMove) {
        QMouseEvent* mouse_event = static_cast<QMouseEvent*>(event);
        if (is_dragging_ && (mouse_event->buttons() & Qt::LeftButton)) {
            target_window_->move(mouse_event->globalPosition().toPoint() - drag_offset_);
            return true;
        }
    }

    if (event->type() == QEvent::MouseButtonRelease) {
        QMouseEvent* mouse_event = static_cast<QMouseEvent*>(event);
        if (mouse_event->button() == Qt::LeftButton) {
            is_dragging_ = false;
            return true;
        }
    }

    return QObject::eventFilter(watched, event);
}
