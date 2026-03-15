#ifndef AUDIO_MANAGER_H
#define AUDIO_MANAGER_H

#include <QObject>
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

    QSoundEffect* click_feedback_sound_;
    QSoundEffect* walk_sound_;
    QSoundEffect* drag_start_sound_;
    QSoundEffect* device_place_sound_;
    QSoundEffect* menu_action_sound_;
    bool is_muted_;
};

#endif // AUDIO_MANAGER_H
