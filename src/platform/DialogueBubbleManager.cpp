#include "platform/DialogueBubbleManager.h"

#include <QFile>
#include <QGuiApplication>
#include <QLabel>
#include <QRandomGenerator>
#include <QScreen>
#include <QStringConverter>
#include <QTextStream>
#include <QWidget>

DialogueBubbleManager::DialogueBubbleManager(QWidget* target_window, QObject* parent)
    : QObject(parent),
      target_window_(target_window),
      bubble_label_(new QLabel(nullptr)),
      is_enabled_(true),
      is_dragging_(false),
      behavior_state_("idle")
{
    bubble_label_->setWindowFlags(Qt::ToolTip | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    bubble_label_->setAttribute(Qt::WA_ShowWithoutActivating, true);
    bubble_label_->setWordWrap(true);
    bubble_label_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    bubble_label_->setMargin(8);
    bubble_label_->setMaximumWidth(180);
    bubble_label_->setStyleSheet(
        "QLabel {"
        "background: rgba(255, 255, 255, 235);"
        "color: #222222;"
        "border: 1px solid rgba(0, 0, 0, 40);"
        "border-radius: 10px;"
        "}"
    );
    bubble_label_->hide();

    hide_timer_.setSingleShot(true);
    follow_timer_.setInterval(40);

    connect(&hide_timer_, &QTimer::timeout, this, [this]() {
        hide_dialogue_bubble();
    });
    connect(&auto_dialogue_timer_, &QTimer::timeout, this, [this]() {
        if (is_dragging_) {
            trigger_random_dialogue("drag");
        } else if (behavior_state_ == "walk") {
            trigger_random_dialogue("walk");
        } else {
            trigger_random_dialogue("idle");
        }

        schedule_next_dialogue();
    });
    connect(&follow_timer_, &QTimer::timeout, this, [this]() {
        update_dialogue_bubble_position();
    });
}

DialogueBubbleManager::~DialogueBubbleManager()
{
    delete bubble_label_;
    bubble_label_ = nullptr;
}

bool DialogueBubbleManager::load_dialogue_config(const QString& file_path)
{
    QFile config_file(file_path);
    if (!config_file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }

    dialogue_pools_.clear();

    QTextStream stream(&config_file);
    stream.setEncoding(QStringConverter::Utf8);
    QString current_section;

    while (!stream.atEnd()) {
        const QString line = stream.readLine().trimmed();
        if (line.startsWith("### ")) {
            current_section = line.mid(4).trimmed();
            continue;
        }

        // Any non-section markdown heading breaks the current dialogue section context.
        if (line.startsWith("#")) {
            current_section.clear();
            continue;
        }

        if (current_section.isEmpty() || !line.startsWith("- ")) {
            continue;
        }

        const QString text = line.mid(2).trimmed();
        if (!text.isEmpty()) {
            dialogue_pools_[current_section].append(text);
        }
    }

    if (dialogue_pools_.isEmpty()) {
        return false;
    }

    if (is_enabled_) {
        schedule_next_dialogue();
    }

    return true;
}

void DialogueBubbleManager::set_enabled(bool enabled)
{
    is_enabled_ = enabled;
    if (!is_enabled_) {
        auto_dialogue_timer_.stop();
        hide_dialogue_bubble();
        return;
    }

    schedule_next_dialogue();
}

void DialogueBubbleManager::set_dragging(bool dragging)
{
    if (is_dragging_ == dragging) {
        return;
    }

    is_dragging_ = dragging;

    if (!is_enabled_) {
        return;
    }

    auto_dialogue_timer_.stop();
    if (is_dragging_) {
        trigger_random_dialogue("drag");
    }
    schedule_next_dialogue();
}

void DialogueBubbleManager::set_behavior_state(const QString& state_name)
{
    if (state_name == "walk") {
        behavior_state_ = "walk";
    } else {
        behavior_state_ = "idle";
    }
}

bool DialogueBubbleManager::is_enabled() const
{
    return is_enabled_;
}

void DialogueBubbleManager::trigger_click_dialogue()
{
    trigger_random_dialogue("click_feedback");
}

void DialogueBubbleManager::trigger_place_device_dialogue()
{
    trigger_random_dialogue("place_device");
}

void DialogueBubbleManager::update_dialogue_bubble_position()
{
    if (bubble_label_ == nullptr || target_window_ == nullptr || !bubble_label_->isVisible()) {
        return;
    }

    const QRect target_rect = target_window_->frameGeometry();
    const QSize bubble_size = bubble_label_->sizeHint();
    const QPoint preferred_point(
        target_rect.left() + (target_rect.width() - bubble_size.width()) / 2,
        target_rect.top() - bubble_size.height() - 8
    );

    QScreen* screen = QGuiApplication::screenAt(target_rect.center());
    if (screen == nullptr) {
        screen = QGuiApplication::primaryScreen();
    }

    QPoint final_point = preferred_point;
    if (screen != nullptr) {
        const QRect area = screen->availableGeometry();
        if (final_point.y() < area.top()) {
            final_point.setY(target_rect.bottom() + 8);
        }
        if (final_point.x() < area.left()) {
            final_point.setX(area.left());
        }
        if (final_point.x() + bubble_size.width() > area.right()) {
            final_point.setX(area.right() - bubble_size.width());
        }
    }

    bubble_label_->move(final_point);
}

void DialogueBubbleManager::schedule_next_dialogue()
{
    if (!is_enabled_ || dialogue_pools_.isEmpty()) {
        return;
    }

    int min_ms = 7000;
    int max_ms = 13000;
    if (is_dragging_) {
        min_ms = 2000;
        max_ms = 4500;
    }

    const int next_ms = QRandomGenerator::global()->bounded(min_ms, max_ms + 1);
    auto_dialogue_timer_.start(next_ms);
}

void DialogueBubbleManager::trigger_random_dialogue(const QString& section_name)
{
    if (!is_enabled_) {
        return;
    }

    const QString text = select_dialogue_text(section_name);
    if (text.isEmpty()) {
        return;
    }

    show_dialogue_bubble(text, 2200);
}

void DialogueBubbleManager::show_dialogue_bubble(const QString& text, int duration_ms)
{
    if (bubble_label_ == nullptr || text.isEmpty()) {
        return;
    }

    bubble_label_->setText(text);
    bubble_label_->adjustSize();
    update_dialogue_bubble_position();
    bubble_label_->show();
    hide_timer_.start(duration_ms);
    if (!follow_timer_.isActive()) {
        follow_timer_.start();
    }
}

void DialogueBubbleManager::hide_dialogue_bubble()
{
    if (bubble_label_ != nullptr) {
        bubble_label_->hide();
    }

    follow_timer_.stop();
}

QString DialogueBubbleManager::select_dialogue_text(const QString& section_name) const
{
    QStringList candidates = dialogue_pools_.value(section_name);
    if (candidates.isEmpty()) {
        candidates = dialogue_pools_.value("common");
    }

    if (candidates.isEmpty()) {
        return QString();
    }

    const int index = QRandomGenerator::global()->bounded(candidates.size());
    return candidates.at(index);
}
