#ifndef ANIMATION_PLAYER_H
#define ANIMATION_PLAYER_H

#include <QObject>
#include <QPixmap>
#include <QTimer>
#include <QVector>

class AnimationPlayer : public QObject
{
    Q_OBJECT

public:
    explicit AnimationPlayer(QObject* parent = nullptr);

    bool load_frames_from_directory(const QString& directory_path, const QString& frame_prefix = QString());
    void start_idle_animation(int interval_ms = 120);
    void stop();

signals:
    void frame_changed(const QPixmap& frame);

private:
    void advance_frame();

    QVector<QPixmap> frames_;
    int current_frame_index_;
    QTimer frame_timer_;
};

#endif // ANIMATION_PLAYER_H
