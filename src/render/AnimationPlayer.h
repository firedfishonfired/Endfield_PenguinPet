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
    void start_one_shot_animation(int interval_ms = 90);
    void stop();

signals:
    void frame_changed(const QPixmap& frame);
    void animation_finished();

private:
    enum class PlaybackMode {
        Loop,
        OneShot
    };

    void emit_current_frame();
    void advance_frame();

    QVector<QPixmap> frames_;
    int current_frame_index_;
    QTimer frame_timer_;
    PlaybackMode playback_mode_;
};

#endif // ANIMATION_PLAYER_H
