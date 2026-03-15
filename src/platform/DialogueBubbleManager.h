#ifndef DIALOGUE_BUBBLE_MANAGER_H
#define DIALOGUE_BUBBLE_MANAGER_H

#include <QObject>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QTimer>

class QLabel;
class QWidget;

class DialogueBubbleManager : public QObject
{
    Q_OBJECT

public:
    explicit DialogueBubbleManager(QWidget* target_window, QObject* parent = nullptr);
    ~DialogueBubbleManager();

    bool load_dialogue_config(const QString& file_path);
    void set_enabled(bool enabled);
    void set_dragging(bool dragging);
    void set_behavior_state(const QString& state_name);
    bool is_enabled() const;
    void trigger_click_dialogue();
    void trigger_place_device_dialogue();
    void update_dialogue_bubble_position();

private:
    void schedule_next_dialogue();
    void trigger_random_dialogue(const QString& section_name);
    void show_dialogue_bubble(const QString& text, int duration_ms);
    void hide_dialogue_bubble();
    QString select_dialogue_text(const QString& section_name) const;

    QWidget* target_window_;
    QLabel* bubble_label_;
    QMap<QString, QStringList> dialogue_pools_;
    QTimer auto_dialogue_timer_;
    QTimer hide_timer_;
    QTimer follow_timer_;
    bool is_enabled_;
    bool is_dragging_;
    QString behavior_state_;
};

#endif // DIALOGUE_BUBBLE_MANAGER_H
