#ifndef AUDIO_MANAGER_H
#define AUDIO_MANAGER_H

#include <QObject>
#include <QVector>
#include <QString>

class QSoundEffect;

class AudioManager : public QObject
{
    Q_OBJECT

public:
    explicit AudioManager(const QString& audio_root_directory, QObject* parent = nullptr);
    ~AudioManager();

    void set_muted(bool muted);
    bool is_muted() const;
    void play_event_sound(const QString& event_name);

private:
    QSoundEffect* create_sound_effect(const QString& file_name);
    QVector<QSoundEffect*> create_sound_pool(const QString& file_name, int pool_size);
    void delete_sound_pool(QVector<QSoundEffect*>& sound_pool);
    void play_sound_from_pool(QVector<QSoundEffect*>& sound_pool, int& next_index);

    QSoundEffect* click_feedback_sound_;
    QSoundEffect* walk_sound_;
    QSoundEffect* drag_start_sound_;
    QSoundEffect* device_place_sound_;
    QSoundEffect* menu_action_sound_;
    QVector<QSoundEffect*> device_spawn_sounds_;
    QVector<QSoundEffect*> device_idle_sounds_;
    QVector<QSoundEffect*> device_interact_sounds_;
    QVector<QSoundEffect*> device_disappear_sounds_;
    int next_device_spawn_sound_index_;
    int next_device_idle_sound_index_;
    int next_device_interact_sound_index_;
    int next_device_disappear_sound_index_;
    bool is_muted_;
};

#endif // AUDIO_MANAGER_H
