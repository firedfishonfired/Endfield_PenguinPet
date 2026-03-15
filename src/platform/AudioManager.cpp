#include "platform/AudioManager.h"

#include <QDir>
#include <QFileInfo>
#include <QSoundEffect>
#include <QUrl>

AudioManager::AudioManager(const QString& audio_root_directory, QObject* parent)
    : QObject(parent),
      click_feedback_sound_(create_sound_effect(QDir(audio_root_directory).filePath("click_feedback.wav"))),
      walk_sound_(create_sound_effect(QDir(audio_root_directory).filePath("walk.wav"))),
      drag_start_sound_(create_sound_effect(QDir(audio_root_directory).filePath("drag_start.wav"))),
      device_place_sound_(create_sound_effect(QDir(audio_root_directory).filePath("device_place/device_place.wav"))),
      menu_action_sound_(create_sound_effect(QDir(audio_root_directory).filePath("menu_action.wav"))),
      is_muted_(false)
{
}

AudioManager::~AudioManager()
{
    delete click_feedback_sound_;
    delete walk_sound_;
    delete drag_start_sound_;
    delete device_place_sound_;
    delete menu_action_sound_;
}

void AudioManager::set_muted(bool muted)
{
    is_muted_ = muted;
}

bool AudioManager::is_muted() const
{
    return is_muted_;
}

void AudioManager::play_event_sound(const QString& event_name)
{
    if (is_muted_) {
        return;
    }

    QSoundEffect* sound_effect = nullptr;
    if (event_name == "click_feedback") {
        sound_effect = click_feedback_sound_;
    } else if (event_name == "walk") {
        sound_effect = walk_sound_;
    } else if (event_name == "drag_start") {
        sound_effect = drag_start_sound_;
    } else if (event_name == "device_place") {
        sound_effect = device_place_sound_;
    } else if (event_name == "menu_action") {
        sound_effect = menu_action_sound_;
    }

    if (sound_effect == nullptr || sound_effect->source().isEmpty()) {
        return;
    }

    sound_effect->play();
}

QSoundEffect* AudioManager::create_sound_effect(const QString& file_name)
{
    if (!QFileInfo::exists(file_name)) {
        return nullptr;
    }

    QSoundEffect* sound_effect = new QSoundEffect(this);
    sound_effect->setSource(QUrl::fromLocalFile(file_name));
    sound_effect->setLoopCount(1);
    sound_effect->setVolume(0.7f);
    return sound_effect;
}
