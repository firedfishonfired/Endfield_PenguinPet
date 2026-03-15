#include "platform/AudioManager.h"

#include <QDir>
#include <QFileInfo>
#include <QSoundEffect>
#include <QUrl>

namespace {
constexpr int k_device_sound_pool_size = 4;
}

AudioManager::AudioManager(const QString& audio_root_directory, QObject* parent)
    : QObject(parent),
      click_feedback_sound_(create_sound_effect(QDir(audio_root_directory).filePath("click_feedback.wav"))),
      walk_sound_(create_sound_effect(QDir(audio_root_directory).filePath("walk.wav"))),
      drag_start_sound_(create_sound_effect(QDir(audio_root_directory).filePath("drag_start.wav"))),
      device_place_sound_(create_sound_effect(QDir(audio_root_directory).filePath("device_place/device_place.wav"))),
      menu_action_sound_(create_sound_effect(QDir(audio_root_directory).filePath("menu_action.wav"))),
      device_spawn_sounds_(create_sound_pool(QDir(audio_root_directory).filePath("device_spawn/device_spawn.wav"), k_device_sound_pool_size)),
      device_idle_sounds_(create_sound_pool(QDir(audio_root_directory).filePath("device_idle/device_idle.wav"), k_device_sound_pool_size)),
      device_interact_sounds_(create_sound_pool(QDir(audio_root_directory).filePath("device_interact/device_interact.wav"), k_device_sound_pool_size)),
      device_disappear_sounds_(create_sound_pool(QDir(audio_root_directory).filePath("device_disappear/device_disappear.wav"), k_device_sound_pool_size)),
      next_device_spawn_sound_index_(0),
      next_device_idle_sound_index_(0),
      next_device_interact_sound_index_(0),
      next_device_disappear_sound_index_(0),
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
    delete_sound_pool(device_spawn_sounds_);
    delete_sound_pool(device_idle_sounds_);
    delete_sound_pool(device_interact_sounds_);
    delete_sound_pool(device_disappear_sounds_);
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
    } else if (event_name == "device_spawn") {
        play_sound_from_pool(device_spawn_sounds_, next_device_spawn_sound_index_);
        return;
    } else if (event_name == "device_idle") {
        play_sound_from_pool(device_idle_sounds_, next_device_idle_sound_index_);
        return;
    } else if (event_name == "device_interact") {
        play_sound_from_pool(device_interact_sounds_, next_device_interact_sound_index_);
        return;
    } else if (event_name == "device_disappear") {
        play_sound_from_pool(device_disappear_sounds_, next_device_disappear_sound_index_);
        return;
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

QVector<QSoundEffect*> AudioManager::create_sound_pool(const QString& file_name, int pool_size)
{
    QVector<QSoundEffect*> sound_pool;
    if (!QFileInfo::exists(file_name)) {
        return sound_pool;
    }

    for (int index = 0; index < pool_size; ++index) {
        QSoundEffect* sound_effect = create_sound_effect(file_name);
        if (sound_effect != nullptr) {
            sound_pool.append(sound_effect);
        }
    }

    return sound_pool;
}

void AudioManager::delete_sound_pool(QVector<QSoundEffect*>& sound_pool)
{
    for (QSoundEffect* sound_effect : sound_pool) {
        delete sound_effect;
    }
    sound_pool.clear();
}

void AudioManager::play_sound_from_pool(QVector<QSoundEffect*>& sound_pool, int& next_index)
{
    if (sound_pool.isEmpty()) {
        return;
    }

    const int start_index = (next_index < 0 || next_index >= sound_pool.size()) ? 0 : next_index;
    for (int offset = 0; offset < sound_pool.size(); ++offset) {
        const int current_index = (start_index + offset) % sound_pool.size();
        QSoundEffect* sound_effect = sound_pool.at(current_index);
        if (sound_effect == nullptr || sound_effect->source().isEmpty() || !sound_effect->isLoaded()) {
            continue;
        }

        next_index = (current_index + 1) % sound_pool.size();
        sound_effect->stop();
        sound_effect->play();
        return;
    }
}
