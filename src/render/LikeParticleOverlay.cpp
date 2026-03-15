#include "render/LikeParticleOverlay.h"

#include <QtMath>
#include <QDateTime>
#include <QPainter>
#include <QPaintEvent>
#include <QRandomGenerator>

namespace {
constexpr int k_overlay_half_width = 150;
constexpr int k_overlay_top_extent = 460;
constexpr int k_overlay_bottom_extent = 110;
constexpr int k_initial_burst_count = 8;
constexpr int k_sustain_particle_count = 2;
constexpr int k_sustain_tick_count = 10;
constexpr int k_sustain_interval_ms = 100;
constexpr int k_update_interval_ms = 16;
constexpr qreal k_upward_acceleration = 280.0;
constexpr qreal k_fade_out_window_ms = 260.0;
constexpr qreal k_particle_size_scale = 1.5;
}

LikeParticleOverlay::LikeParticleOverlay(const QString& icon_path, QWidget* parent)
    : QWidget(parent),
      icon_pixmap_(icon_path),
      emission_ticks_remaining_(0),
      last_tick_ms_(0)
{
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAttribute(Qt::WA_NoSystemBackground, true);
    setAttribute(Qt::WA_TransparentForMouseEvents, true);

    connect(&update_timer_, &QTimer::timeout, this, &LikeParticleOverlay::update_particles);
    connect(&emission_timer_, &QTimer::timeout, this, [this]() {
        if (emission_ticks_remaining_ <= 0) {
            emission_timer_.stop();
            return;
        }

        emit_burst(QPointF(width() / 2.0, k_overlay_top_extent), k_sustain_particle_count);
        --emission_ticks_remaining_;
    });
}

void LikeParticleOverlay::play(const QPoint& global_origin)
{
    effect_origin_ = global_origin;
    particles_.clear();
    emission_ticks_remaining_ = k_sustain_tick_count;

    setGeometry(global_origin.x() - k_overlay_half_width,
                global_origin.y() - k_overlay_top_extent,
                k_overlay_half_width * 2,
                k_overlay_top_extent + k_overlay_bottom_extent);

    emit_burst(QPointF(width() / 2.0, k_overlay_top_extent), k_initial_burst_count);
    show();
    raise();

    last_tick_ms_ = QDateTime::currentMSecsSinceEpoch();
    update_timer_.start(k_update_interval_ms);
    emission_timer_.start(k_sustain_interval_ms);
    update();
}

void LikeParticleOverlay::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    if (icon_pixmap_.isNull() || particles_.isEmpty()) {
        return;
    }

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    for (const Particle& particle : particles_) {
        const qreal opacity = compute_opacity(particle);
        if (opacity <= 0.0) {
            continue;
        }

        const qreal size = qMax(8.0, particle.size);
        const QPointF draw_position = compute_draw_position(particle);
        const QRectF target_rect(draw_position.x() - (size / 2.0),
                                 draw_position.y() - (size / 2.0),
                                 size,
                                 size);

        painter.save();
        painter.setOpacity(opacity);
        painter.translate(target_rect.center());
        painter.rotate(particle.rotation_deg);
        painter.translate(-target_rect.center());
        painter.drawPixmap(target_rect, icon_pixmap_, QRectF(icon_pixmap_.rect()));
        painter.restore();
    }
}

void LikeParticleOverlay::update_particles()
{
    const qint64 now_ms = QDateTime::currentMSecsSinceEpoch();
    const qreal delta_seconds = qMax<qreal>(0.001, (now_ms - last_tick_ms_) / 1000.0);
    last_tick_ms_ = now_ms;

    for (Particle& particle : particles_) {
        particle.age_ms += delta_seconds * 1000.0;
        particle.velocity.ry() -= k_upward_acceleration * delta_seconds;
        particle.base_position += particle.velocity * delta_seconds;
    }

    for (int index = particles_.size() - 1; index >= 0; --index) {
        if (particles_.at(index).age_ms >= particles_.at(index).lifetime_ms) {
            particles_.removeAt(index);
        }
    }

    if (particles_.isEmpty() && !emission_timer_.isActive()) {
        stop_effect();
        return;
    }

    update();
}

void LikeParticleOverlay::emit_burst(const QPointF& local_origin, int particle_count)
{
    for (int index = 0; index < particle_count; ++index) {
        particles_.append(create_particle(local_origin));
    }
}

LikeParticleOverlay::Particle LikeParticleOverlay::create_particle(const QPointF& local_origin) const
{
    QRandomGenerator* random = QRandomGenerator::global();
    const qreal angle = random->bounded(6.28318530718);
    const qreal radial_speed = 70.0 + random->bounded(110.0);
    const qreal upward_boost = 60.0 + random->bounded(110.0);

    return {
        local_origin,
        QPointF(std::cos(angle) * radial_speed, std::sin(angle) * radial_speed - upward_boost),
        0.0,
        760.0 + random->bounded(360.0),
        4.0 + random->bounded(6.0),
        2.2 + random->bounded(1.8),
        random->bounded(6.28318530718),
        (14.0 + random->bounded(10.0)) * k_particle_size_scale,
        -14.0 + random->bounded(28.0)
    };
}

qreal LikeParticleOverlay::compute_opacity(const Particle& particle) const
{
    const qreal remaining_ms = particle.lifetime_ms - particle.age_ms;
    if (remaining_ms <= 0.0) {
        return 0.0;
    }

    if (remaining_ms >= k_fade_out_window_ms) {
        return 1.0;
    }

    return qBound<qreal>(0.0, remaining_ms / k_fade_out_window_ms, 1.0);
}

QPointF LikeParticleOverlay::compute_draw_position(const Particle& particle) const
{
    const qreal age_seconds = particle.age_ms / 1000.0;
    const qreal wobble_x = std::sin((age_seconds * particle.wobble_frequency_hz * 6.28318530718) + particle.wobble_phase) *
                           particle.wobble_amplitude;
    return particle.base_position + QPointF(wobble_x, 0.0);
}

void LikeParticleOverlay::stop_effect()
{
    update_timer_.stop();
    emission_timer_.stop();
    hide();
}
