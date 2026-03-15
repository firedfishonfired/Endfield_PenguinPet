#include "render/DeviceLifeRingWidget.h"

#include <QFont>
#include <QPainter>
#include <QPaintEvent>

DeviceLifeRingWidget::DeviceLifeRingWidget(QWidget* parent)
    : QWidget(parent),
      life_value_(0),
      font_size_(11),
      text_offset_x_(0),
      text_offset_y_(0)
{
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
}

void DeviceLifeRingWidget::set_life_value(int life_value)
{
    if (life_value_ == life_value) {
        return;
    }

    life_value_ = life_value;
    update();
}

void DeviceLifeRingWidget::set_ring_pixmap(const QPixmap& ring_pixmap)
{
    ring_pixmap_ = ring_pixmap;
    update();
}

void DeviceLifeRingWidget::set_text_layout(int font_size, int offset_x, int offset_y)
{
    font_size_ = font_size;
    text_offset_x_ = offset_x;
    text_offset_y_ = offset_y;
    update();
}

void DeviceLifeRingWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    if (!ring_pixmap_.isNull()) {
        painter.drawPixmap(rect(), ring_pixmap_);
    }

    QRectF text_rect = rect().adjusted(18 + text_offset_x_, 0 + text_offset_y_, -18 + text_offset_x_, 0 + text_offset_y_);
    QFont font(QStringLiteral("Microsoft YaHei"), font_size_, QFont::Bold);
    painter.setFont(font);

    painter.setPen(QColor(0, 0, 0, 150));
    painter.drawText(text_rect.translated(1, 1), Qt::AlignCenter, QString::number(life_value_));

    painter.setPen(Qt::white);
    painter.drawText(text_rect, Qt::AlignCenter, QString::number(life_value_));
}
