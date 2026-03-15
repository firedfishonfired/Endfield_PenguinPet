#include "render/AnimationPlayer.h"

#include <QDir>
#include <QStringList>

AnimationPlayer::AnimationPlayer(QObject* parent)
    : QObject(parent),
      current_frame_index_(0),
      playback_mode_(PlaybackMode::Loop)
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
    return true;
}

void AnimationPlayer::start_idle_animation(int interval_ms)
{
    if (frames_.isEmpty()) {
        return;
    }

    playback_mode_ = PlaybackMode::Loop;
    emit_current_frame();
    frame_timer_.start(interval_ms);
}

void AnimationPlayer::start_one_shot_animation(int interval_ms)
{
    if (frames_.isEmpty()) {
        return;
    }

    playback_mode_ = PlaybackMode::OneShot;
    emit_current_frame();
    frame_timer_.start(interval_ms);
}

void AnimationPlayer::stop()
{
    frame_timer_.stop();
}

void AnimationPlayer::emit_current_frame()
{
    if (frames_.isEmpty() || current_frame_index_ < 0 || current_frame_index_ >= frames_.size()) {
        return;
    }

    emit frame_changed(frames_.at(current_frame_index_));
}

void AnimationPlayer::advance_frame()
{
    if (frames_.isEmpty()) {
        return;
    }

    if (playback_mode_ == PlaybackMode::OneShot) {
        if (current_frame_index_ >= frames_.size() - 1) {
            frame_timer_.stop();
            emit animation_finished();
            return;
        }

        current_frame_index_ += 1;
        emit frame_changed(frames_.at(current_frame_index_));
        return;
    }

    current_frame_index_ = (current_frame_index_ + 1) % frames_.size();
    emit frame_changed(frames_.at(current_frame_index_));
}
