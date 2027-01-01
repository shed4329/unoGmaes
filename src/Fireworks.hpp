#pragma once

#include <SFML/Graphics.hpp>

#include <random>
#include <vector>

namespace uno {

class Fireworks {
public:
    void start(unsigned width, unsigned height);
    void stop();
    void update(float dt);
    void draw(sf::RenderTarget& target) const;
    bool active() const { return active_; }
    int consumeBursts();

private:
    struct Particle {
        sf::Vector2f pos;
        sf::Vector2f prev;
        sf::Vector2f vel;
        sf::Color color;
        float life = 0.0f;
        float maxLife = 1.0f;
        float size = 2.0f;
        float drag = 0.4f;
        float gravity = 90.0f;
        bool sparkle = false;
    };

    struct Rocket {
        sf::Vector2f pos;
        sf::Vector2f vel;
        sf::Color color;
        float targetY = 0.0f;
        std::vector<sf::Vector2f> trail;
    };

    struct Flash {
        sf::Vector2f pos;
        sf::Color color;
        float life = 0.0f;
        float maxLife = 0.28f;
        float radius = 18.0f;
    };

    float random(float min, float max);
    sf::Color randomColor();
    void launch();
    void explode(const Rocket& rocket);
    void spawnBurst(sf::Vector2f origin, sf::Color color, int count, float speed, float life, float size,
                    float gravity, float drag);

    unsigned width_ = 1180;
    unsigned height_ = 640;
    bool active_ = false;
    float launchTimer_ = 0.0f;
    int pendingBursts_ = 0;
    std::mt19937 rng_{std::random_device{}()};
    std::vector<Rocket> rockets_;
    std::vector<Particle> particles_;
    std::vector<Flash> flashes_;
};

}  // namespace uno
