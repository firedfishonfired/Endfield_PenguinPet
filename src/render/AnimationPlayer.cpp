#include "render/AnimationPlayer.h"

#include <QDir>
#include <QStringList>

AnimationPlayer::AnimationPlayer(QObject* parent)
    : QObject(parent),
      current_frame_index_(0)
{
    connect(&frame_timer_, &QTimer::timeout, this, [this]() {
        advance_frame();
    });
}

bool AnimationPlayer::load_frames_from_directory(const QString& directory_path, const QString& frame_prefix)
{
    QDir frame_directory(directory_path);
    if (!frame_directory.exists()) {
        return false;
    }

    const QStringList frame_files = frame_directory.entryList(
        QStringList() << "*.png",
        QDir::Files,
        QDir::Name
    );

    if (frame_files.isEmpty()) {
        return false;
    }

    frames_.clear();
    for (const QString& frame_file : frame_files) {
        if (!frame_prefix.isEmpty() && !frame_file.startsWith(frame_prefix, Qt::CaseInsensitive)) {
            continue;
        }

        const QPixmap frame(frame_directory.filePath(frame_file));
        if (!frame.isNull()) {
            frames_.append(frame);
        }
    }

    if (frames_.isEmpty()) {
        return false;
    }

    current_frame_index_ = 0;
    emit frame_changed(frames_.at(current_frame_index_));
    return true;
}

void AnimationPlayer::start_idle_animation(int interval_ms)
{
    if (frames_.isEmpty()) {
        return;
    }

    frame_timer_.start(interval_ms);
}

void AnimationPlayer::stop()
{
    frame_timer_.stop();
}

void AnimationPlayer::advance_frame()
{
    if (frames_.isEmpty()) {
        return;
    }

    current_frame_index_ = (current_frame_index_ + 1) % frames_.size();
    emit frame_changed(frames_.at(current_frame_index_));
}
