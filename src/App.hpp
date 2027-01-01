#pragma once

#include "Assets.hpp"
#include "Fireworks.hpp"
#include "Match.hpp"

#include <SFML/Graphics.hpp>

#include <string>
#include <vector>

namespace uno {

struct Button {
    sf::FloatRect bounds;
    std::string label;
    sf::Color color;
    std::string textureKey;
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
    void showBanner(const std::string& text, float seconds = 1.8f);
    void playCardAt(int cardIndex);
    void drawFromPile();
    void passTurn();
    void callUno();
    void goToMenu();
    void beginCelebration();
    void stopCelebration();

    void drawMenu();
    void drawGame();
    void drawDialog(const std::string& title, const std::string& body);
    void drawButton(const Button& button, bool hover);
    void drawImageButton(const Button& button, bool hover);
    void drawIconButton(const Button& button, bool hover, const std::string& caption);
    void drawCard(const Card& card, sf::Vector2f pos, float scale, bool highlight, bool dim);
    void drawBack(sf::Vector2f pos, float scale, float rotation);
    void drawHands();
    void drawCenter();
    void drawHud();
    void drawSeat(int index, sf::Vector2f namePos, const char* arrowKey);
    void drawColorPicker();
    void drawResult();
    void drawAnimation();
    void drawBanner();
    void startAnimation(AnimKind kind);
    void maybeAnimate(const Card& card);
    void updateCursor();

    int hitButton(const std::vector<Button>& buttons, sf::Vector2f point) const;
    int hitHumanCard(sf::Vector2f point) const;
    sf::Vector2f mouse() const;
    void layoutMenu();
    void layoutHud();
    void layoutHumanCards();
    bool humanChoosingColor() const;
    bool humanCanDraw() const;
    bool saveScreenshot(const std::string& name);

    sf::RenderWindow window_;
    Assets assets_;
    Match match_;
    Fireworks fireworks_;
    sf::Clock clock_;
    sf::Cursor handCursor_;
    sf::Cursor arrowCursor_;
    bool hasHandCursor_ = false;
    bool hasArrowCursor_ = false;
    bool cursorHand_ = false;

    enum class Screen { Menu, Game } screen_ = Screen::Menu;
    enum class Overlay { None, Intro, About, Color, Result } overlay_ = Overlay::None;

    std::vector<sf::FloatRect> humanCardBounds_;
    std::vector<Button> menuButtons_;
    std::vector<Button> hudButtons_;
    std::vector<Button> colorButtons_;
    std::vector<Button> resultButtons_;
    sf::FloatRect drawPileBounds_{};
    sf::FloatRect unoButtonBounds_{};
    sf::FloatRect passButtonBounds_{};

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
    std::uint32_t seed_ = 1;
};

}  // namespace uno
