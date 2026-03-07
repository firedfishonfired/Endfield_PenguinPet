#include "WindowManager.h"

#include <QCoreApplication>
#include <QDir>
#include <QLabel>
#include <Qt>

#include "pet/DragController.h"
#include "render/AnimationPlayer.h"

WindowManager::WindowManager()
    : sprite_label_(nullptr),
      drag_controller_(nullptr),
      animation_player_(nullptr)
{
    window_.setWindowFlags(
        Qt::FramelessWindowHint |
        Qt::WindowStaysOnTopHint |
        Qt::Tool
    );

    window_.setAttribute(Qt::WA_TranslucentBackground, true);
    window_.setAttribute(Qt::WA_NoSystemBackground, true);
    window_.setAutoFillBackground(false);
    window_.resize(220, 220);

    sprite_label_ = new QLabel(&window_);
    sprite_label_->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    sprite_label_->setAlignment(Qt::AlignCenter);
    sprite_label_->setGeometry(0, 0, window_.width(), window_.height());

    drag_controller_ = new DragController(&window_);

    setup_idle_animation();
}

WindowManager::~WindowManager()
{
    if (animation_player_ != nullptr) {
        animation_player_->stop();
        delete animation_player_;
        animation_player_ = nullptr;
    }

    delete drag_controller_;
    drag_controller_ = nullptr;
}

void WindowManager::show()
{
    window_.show();
}

void WindowManager::setup_idle_animation()
{
    animation_player_ = new AnimationPlayer();

    QObject::connect(animation_player_, &AnimationPlayer::frame_changed, &window_, [this](const QPixmap& frame) {
        if (frame.isNull()) {
            return;
        }

        sprite_label_->setPixmap(frame);
        sprite_label_->setGeometry(0, 0, frame.width(), frame.height());
        window_.setFixedSize(frame.size());
    });

    const QString assets_directory = resolve_assets_directory();
    if (animation_player_->load_frames_from_directory(assets_directory)) {
        animation_player_->start_idle_animation(150);
    }
}

QString WindowManager::resolve_assets_directory() const
{
    const QString default_assets = QString::fromUtf8(PROJECT_ROOT_DIR) + "/assets/testCharacterPNG";
    if (QDir(default_assets).exists()) {
        return default_assets;
    }

    const QString app_directory = QCoreApplication::applicationDirPath();
    const QString fallback_one = QDir::cleanPath(app_directory + "/../assets/testCharacterPNG");
    if (QDir(fallback_one).exists()) {
        return fallback_one;
    }

    const QString fallback_two = QDir::cleanPath(app_directory + "/../../assets/testCharacterPNG");
    if (QDir(fallback_two).exists()) {
        return fallback_two;
    }

    return default_assets;
}
