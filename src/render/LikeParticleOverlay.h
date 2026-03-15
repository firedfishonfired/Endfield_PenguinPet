#ifndef LIKE_PARTICLE_OVERLAY_H
#define LIKE_PARTICLE_OVERLAY_H

#include <QList>
#include <QPixmap>
#include <QPoint>
#include <QPointF>
#include <QTimer>
#include <QWidget>

class LikeParticleOverlay : public QWidget
{
    Q_OBJECT

public:
    explicit LikeParticleOverlay(const QString& icon_path, QWidget* parent = nullptr);
    void play(const QPoint& global_origin);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    struct Particle {
        QPointF base_position;
        QPointF velocity;
        qreal age_ms;
        qreal lifetime_ms;
        qreal wobble_amplitude;
        qreal wobble_frequency_hz;
        qreal wobble_phase;
        qreal size;
        qreal rotation_deg;
    };

    void update_particles();
    void emit_burst(const QPointF& local_origin, int particle_count);
    Particle create_particle(const QPointF& local_origin) const;
    qreal compute_opacity(const Particle& particle) const;
    QPointF compute_draw_position(const Particle& particle) const;
    void stop_effect();

    QList<Particle> particles_;
    QPixmap icon_pixmap_;
    QTimer update_timer_;
    QTimer emission_timer_;
    QPoint effect_origin_;
    int emission_ticks_remaining_;
    qint64 last_tick_ms_;
};

#endif // LIKE_PARTICLE_OVERLAY_H
