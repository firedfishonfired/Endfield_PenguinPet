#ifndef DRAG_CONTROLLER_H
#define DRAG_CONTROLLER_H

#include <QObject>
#include <QPoint>

class QWidget;

class DragController : public QObject
{
public:
    explicit DragController(QWidget* target_window);
    bool is_dragging() const;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    QWidget* target_window_;
    bool is_dragging_;
    QPoint drag_offset_;
};

#endif // DRAG_CONTROLLER_H
