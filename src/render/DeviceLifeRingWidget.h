#ifndef DEVICE_LIFE_RING_WIDGET_H
#define DEVICE_LIFE_RING_WIDGET_H

#include <QPixmap>
#include <QWidget>

class DeviceLifeRingWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DeviceLifeRingWidget(QWidget* parent = nullptr);

    void set_life_value(int life_value);
    void set_ring_pixmap(const QPixmap& ring_pixmap);
    void set_text_layout(int font_size, int offset_x, int offset_y);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    int life_value_;
    int font_size_;
    int text_offset_x_;
    int text_offset_y_;
    QPixmap ring_pixmap_;
};

#endif // DEVICE_LIFE_RING_WIDGET_H
