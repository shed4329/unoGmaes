#include "Fireworks.hpp"

#include <algorithm>
#include <cmath>

namespace uno {
namespace {

constexpr float kPi = 3.14159265f;
constexpr std::size_t kMaxParticles = 1400;

}  // namespace

void Fireworks::start(unsigned width, unsigned height) {
    width_ = width;
    height_ = height;
    active_ = true;
    launchTimer_ = 0.0f;
    pendingBursts_ = 0;
    rockets_.clear();
    particles_.clear();
    flashes_.clear();
    launch();
    launch();
    launch();
    launch();
}

void Fireworks::stop() {
    active_ = false;
    rockets_.clear();
    particles_.clear();
    flashes_.clear();
    pendingBursts_ = 0;
}

float Fireworks::random(float min, float max) {
    std::uniform_real_distribution<float> dist(min, max);
    return dist(rng_);
}

sf::Color Fireworks::randomColor() {
    const sf::Color palette[] = {
        sf::Color(255, 214, 90),
        sf::Color(255, 86, 86),
        sf::Color(86, 214, 255),
        sf::Color(120, 255, 140),
        sf::Color(255, 120, 220),
        sf::Color(255, 255, 255),
        sf::Color(255, 160, 64),
        sf::Color(180, 140, 255),
    };
    std::uniform_int_distribution<int> dist(0, 7);
    return palette[dist(rng_)];
}

void Fireworks::launch() {
    if (!active_) {
        return;
    }
    Rocket rocket;
    rocket.pos = {random(width_ * 0.08f, width_ * 0.92f), static_cast<float>(height_) + 10.0f};
    rocket.vel = {random(-90.0f, 90.0f), random(-640.0f, -500.0f)};
    rocket.color = randomColor();
    rocket.targetY = random(height_ * 0.08f, height_ * 0.38f);
    rockets_.push_back(std::move(rocket));
}

void Fireworks::spawnBurst(sf::Vector2f origin, sf::Color color, int count, float speed, float life, float size,
                           float gravity, float drag) {
    for (int i = 0; i < count; ++i) {
        if (particles_.size() >= kMaxParticles) {
            return;
        }
        const float angle = (static_cast<float>(i) / static_cast<float>(count)) * kPi * 2.0f + random(-0.12f, 0.12f);
        const float magnitude = speed * random(0.42f, 1.0f);
        Particle particle;
        particle.pos = origin;
        particle.prev = origin;
        particle.vel = {std::cos(angle) * magnitude, std::sin(angle) * magnitude};
        particle.color = color;
        if (random(0.0f, 1.0f) < 0.18f) {
            particle.color = sf::Color(255, 248, 220);
        }
        particle.maxLife = life * random(0.72f, 1.18f);
        particle.life = particle.maxLife;
        particle.size = size * random(0.75f, 1.3f);
        particle.drag = drag * random(0.8f, 1.2f);
        particle.gravity = gravity * random(0.85f, 1.2f);
        particle.sparkle = random(0.0f, 1.0f) < 0.4f;
        particles_.push_back(particle);
    }
}

void Fireworks::explode(const Rocket& rocket) {
    const float style = random(0.0f, 3.0f);
    if (style < 1.0f) {
        spawnBurst(rocket.pos, rocket.color, 96, random(210.0f, 300.0f), random(1.5f, 2.1f), 4.4f, 150.0f, 0.55f);
        spawnBurst(rocket.pos, sf::Color(255, 236, 170), 36, random(70.0f, 120.0f), random(0.8f, 1.2f), 2.8f, 90.0f, 0.8f);
    } else if (style < 2.0f) {
        spawnBurst(rocket.pos, rocket.color, 72, random(160.0f, 230.0f), random(1.8f, 2.5f), 3.8f, 210.0f, 0.28f);
        spawnBurst(rocket.pos, sf::Color(255, 210, 90), 40, random(90.0f, 140.0f), random(1.4f, 2.0f), 3.2f, 180.0f, 0.35f);
    } else {
        spawnBurst(rocket.pos, rocket.color, 84, random(190.0f, 270.0f), random(1.4f, 1.9f), 4.2f, 130.0f, 0.62f);
        spawnBurst(rocket.pos, randomColor(), 48, random(110.0f, 170.0f), random(1.1f, 1.6f), 3.4f, 120.0f, 0.7f);
    }

    Flash flash;
    flash.pos = rocket.pos;
    flash.color = rocket.color;
    flash.life = flash.maxLife;
    flash.radius = random(22.0f, 34.0f);
    flashes_.push_back(flash);
    ++pendingBursts_;
}

void Fireworks::update(float dt) {
    if (!active_) {
        return;
    }
    dt = std::min(dt, 0.05f);

    launchTimer_ -= dt;
    if (launchTimer_ <= 0.0f) {
        launch();
        launch();
        if (random(0.0f, 1.0f) < 0.55f) {
            launch();
        }
        launchTimer_ = random(0.22f, 0.48f);
    }

    for (auto& rocket : rockets_) {
        rocket.trail.push_back(rocket.pos);
        if (rocket.trail.size() > 16) {
            rocket.trail.erase(rocket.trail.begin());
        }
        rocket.vel.y += 160.0f * dt;
        rocket.pos += rocket.vel * dt;
        if (particles_.size() < kMaxParticles) {
            Particle spark;
            spark.pos = rocket.pos;
            spark.prev = rocket.pos;
            spark.vel = {random(-28.0f, 28.0f), random(20.0f, 70.0f)};
            spark.color = rocket.color;
            spark.maxLife = 0.34f;
            spark.life = spark.maxLife;
            spark.size = 2.2f;
            spark.drag = 1.0f;
            spark.gravity = 50.0f;
            particles_.push_back(spark);
        }
    }

    std::vector<Rocket> live;
    live.reserve(rockets_.size());
    for (const auto& rocket : rockets_) {
        if (rocket.pos.y <= rocket.targetY || rocket.vel.y >= -40.0f) {
            explode(rocket);
        } else {
            live.push_back(rocket);
        }
    }
    rockets_.swap(live);

    for (auto& particle : particles_) {
        particle.prev = particle.pos;
        particle.vel.x *= std::max(0.0f, 1.0f - particle.drag * dt);
        particle.vel.y *= std::max(0.0f, 1.0f - particle.drag * dt);
        particle.vel.y += particle.gravity * dt;
        particle.pos += particle.vel * dt;
        particle.life -= dt;
    }
    particles_.erase(std::remove_if(particles_.begin(), particles_.end(),
                                    [](const Particle& particle) { return particle.life <= 0.0f; }),
                     particles_.end());

    for (auto& flash : flashes_) {
        flash.life -= dt;
        flash.radius += 90.0f * dt;
    }
    flashes_.erase(std::remove_if(flashes_.begin(), flashes_.end(),
                                  [](const Flash& flash) { return flash.life <= 0.0f; }),
                   flashes_.end());
}

void Fireworks::draw(sf::RenderTarget& target) const {
    if (!active_) {
        return;
    }

    sf::CircleShape dot(1.0f, 16);
    sf::RectangleShape streak;

    for (const auto& flash : flashes_) {
        const float fade = std::max(0.0f, flash.life / flash.maxLife);
        sf::CircleShape glow(flash.radius, 24);
        glow.setOrigin(flash.radius, flash.radius);
        glow.setPosition(flash.pos);
        sf::Color color = flash.color;
        color.a = static_cast<sf::Uint8>(90 * fade);
        glow.setFillColor(color);
        target.draw(glow, sf::BlendAdd);

        sf::CircleShape core(flash.radius * 0.35f, 18);
        core.setOrigin(core.getRadius(), core.getRadius());
        core.setPosition(flash.pos);
        core.setFillColor(sf::Color(255, 255, 240, static_cast<sf::Uint8>(180 * fade)));
        target.draw(core, sf::BlendAdd);
    }

    for (const auto& rocket : rockets_) {
        for (std::size_t i = 0; i < rocket.trail.size(); ++i) {
            const float t = static_cast<float>(i + 1) / static_cast<float>(rocket.trail.size());
            sf::Color color = rocket.color;
            color.a = static_cast<sf::Uint8>(50 + 180 * t);
            dot.setRadius(1.6f + 2.2f * t);
            dot.setOrigin(dot.getRadius(), dot.getRadius());
            dot.setPosition(rocket.trail[i]);
            dot.setFillColor(color);
            target.draw(dot, sf::BlendAdd);
        }
        dot.setRadius(4.4f);
        dot.setOrigin(4.4f, 4.4f);
        dot.setPosition(rocket.pos);
        dot.setFillColor(sf::Color(255, 255, 230));
        target.draw(dot, sf::BlendAdd);
    }

    for (const auto& particle : particles_) {
        const float fade = std::max(0.0f, particle.life / particle.maxLife);
        float glow = fade;
        if (particle.sparkle) {
            glow *= 0.4f + 0.6f * std::abs(std::sin(particle.life * 26.0f));
        }
        sf::Color color = particle.color;
        color.a = static_cast<sf::Uint8>(std::min(255.0f, 255.0f * glow));

        const sf::Vector2f delta = particle.pos - particle.prev;
        const float length = std::sqrt(delta.x * delta.x + delta.y * delta.y);
        if (length > 1.2f) {
            streak.setSize({length, std::max(1.6f, particle.size * 0.7f)});
            streak.setOrigin(0.0f, streak.getSize().y / 2.0f);
            streak.setPosition(particle.prev);
            streak.setRotation(std::atan2(delta.y, delta.x) * 180.0f / kPi);
            sf::Color trail = color;
            trail.a = static_cast<sf::Uint8>(color.a * 0.7f);
            streak.setFillColor(trail);
            target.draw(streak, sf::BlendAdd);
        }

        dot.setRadius(particle.size * (0.75f + 0.55f * fade));
        dot.setOrigin(dot.getRadius(), dot.getRadius());
        dot.setPosition(particle.pos);
        dot.setFillColor(color);
        target.draw(dot, sf::BlendAdd);

        if (fade > 0.25f) {
            sf::Color halo = color;
            halo.a = static_cast<sf::Uint8>(color.a * 0.32f);
            dot.setRadius(particle.size * 2.8f);
            dot.setOrigin(dot.getRadius(), dot.getRadius());
            dot.setFillColor(halo);
            target.draw(dot, sf::BlendAdd);
        }
    }
}

int Fireworks::consumeBursts() {
    const int bursts = pendingBursts_;
    pendingBursts_ = 0;
    return bursts;
}

}  // namespace uno
