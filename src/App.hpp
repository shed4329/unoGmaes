#pragma once

#include "Assets.hpp"
#include "Match.hpp"

#include <SFML/Graphics.hpp>

#include <string>
#include <vector>

namespace uno {

struct Button {
    sf::FloatRect bounds;
    std::string label;
    sf::Color color;
};

class App {
public:
    explicit App(bool screenshotMode, std::string screenshotDir);
    int run();

private:
    void handleEvent(const sf::Event& event);
    void update(float dt);
    void render();

    void startGame(std::uint32_t seed);
    void loadGame();
    void saveGame();
    void updateAi(float dt);
    void afterHumanAction();

    void drawMenu();
    void drawGame();
    void drawDialog(const std::string& title, const std::string& body);
    void drawButton(const Button& button, bool hover);
    void drawCard(const Card& card, sf::Vector2f pos, float scale, bool highlight);
    void drawBack(sf::Vector2f pos, float scale, float rotation);
    void drawHands();
    void drawCenter();
    void drawHud();
    void drawColorPicker();
    void drawResult();
    void drawAnimation();
    void startAnimation(AnimKind kind);
    void maybeAnimate(const Card& card);

    int hitButton(const std::vector<Button>& buttons, sf::Vector2f point) const;
    int hitHumanCard(sf::Vector2f point) const;
    sf::Vector2f mouse() const;
    void layoutHumanCards();
    bool saveScreenshot(const std::string& name);

    sf::RenderWindow window_;
    Assets assets_;
    Match match_;
    sf::Clock clock_;

    enum class Screen { Menu, Game } screen_ = Screen::Menu;
    enum class Overlay { None, Intro, About, Color, Result } overlay_ = Overlay::None;

    std::vector<sf::FloatRect> humanCardBounds_;
    std::vector<Button> menuButtons_;
    std::vector<Button> hudButtons_;
    std::vector<Button> colorButtons_;
    std::vector<Button> resultButtons_;

    float aiTimer_ = 0.0f;
    float bannerTimer_ = 0.0f;
    std::string banner_;
    int hoverCard_ = -1;
    AnimKind animKind_ = AnimKind::Reverse;
    bool animating_ = false;
    int animFrame_ = 0;
    float animTimer_ = 0.0f;
    bool screenshotMode_ = false;
    std::string screenshotDir_;
    int screenshotStep_ = 0;
    std::uint32_t seed_ = 1;
};

}  // namespace uno
