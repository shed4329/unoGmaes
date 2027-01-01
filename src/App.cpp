#include "App.hpp"

#include "Ai.hpp"
#include "Log.hpp"
#include "Save.hpp"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <filesystem>

namespace uno {
namespace {

constexpr unsigned kWidth = 1180;
constexpr unsigned kHeight = 640;
constexpr float kHumanCardScale = 0.62f;
constexpr float kCenterCardScale = 0.68f;
constexpr float kSideCardScale = 0.32f;

sf::String utf8(const std::string& content) {
    return sf::String::fromUtf8(content.begin(), content.end());
}

sf::Text makeText(const sf::Font& font, const std::string& content, unsigned size, sf::Color color) {
    sf::Text text(utf8(content), font, size);
    text.setFillColor(color);
    return text;
}

void centerOrigin(sf::Text& text) {
    const auto bounds = text.getLocalBounds();
    text.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top + bounds.height / 2.0f);
}

void drawPlate(sf::RenderWindow& window, sf::FloatRect bounds, sf::Color fill, sf::Color outline = sf::Color(255, 255, 255, 40)) {
    sf::RectangleShape plate({bounds.width, bounds.height});
    plate.setPosition(bounds.left, bounds.top);
    plate.setFillColor(fill);
    plate.setOutlineThickness(1.5f);
    plate.setOutlineColor(outline);
    window.draw(plate);
}

}  // namespace

App::App(bool screenshotMode, std::string screenshotDir)
    : window_(sf::VideoMode(kWidth, kHeight), "UNO", sf::Style::Close),
      screenshotMode_(screenshotMode),
      screenshotDir_(std::move(screenshotDir)) {
    window_.setFramerateLimit(60);
    window_.setPosition({40, 28});
    if (!assets_.load()) {
        throw std::runtime_error("资源初始化失败");
    }
    if (assets_.hasMusic()) {
        assets_.music().play();
    }

    hasHandCursor_ = handCursor_.loadFromSystem(sf::Cursor::Hand);
    hasArrowCursor_ = arrowCursor_.loadFromSystem(sf::Cursor::Arrow);

    layoutMenu();
    layoutHud();
    colorButtons_ = {
        {{0, 0, 72, 72}, "红", toSfColor(Color::Red), "red"},
        {{0, 0, 72, 72}, "黄", toSfColor(Color::Yellow), "yellow"},
        {{0, 0, 72, 72}, "绿", toSfColor(Color::Green), "green"},
        {{0, 0, 72, 72}, "蓝", toSfColor(Color::Blue), "blue"},
    };
    resultButtons_ = {
        {{390, 392, 180, 50}, "再来一局", sf::Color(42, 108, 214), ""},
        {{610, 392, 180, 50}, "回到菜单", sf::Color(70, 70, 78), ""},
    };

    if (screenshotMode_) {
        std::filesystem::create_directories(screenshotDir_);
        window_.setVisible(false);
    }
}

int App::run() {
    if (screenshotMode_) {
        render();
        saveScreenshot("01-menu.png");
        overlay_ = Overlay::Intro;
        render();
        saveScreenshot("02-intro.png");
        overlay_ = Overlay::None;
        startGame(2026);
        if (match_.phase() == TurnPhase::ChooseColor) {
            render();
            saveScreenshot("03-color.png");
            match_.chooseColor(Color::Red);
            overlay_ = Overlay::None;
        }
        render();
        saveScreenshot("04-table.png");
        return 0;
    }

    while (window_.isOpen()) {
        sf::Event event;
        while (window_.pollEvent(event)) {
            handleEvent(event);
        }
        update(clock_.restart().asSeconds());
        render();
    }
    return 0;
}

sf::Vector2f App::mouse() const {
    const auto pos = sf::Mouse::getPosition(window_);
    return {static_cast<float>(pos.x), static_cast<float>(pos.y)};
}

int App::hitButton(const std::vector<Button>& buttons, sf::Vector2f point) const {
    for (int i = 0; i < static_cast<int>(buttons.size()); ++i) {
        if (buttons[i].bounds.contains(point)) {
            return i;
        }
    }
    return -1;
}

void App::layoutMenu() {
    menuButtons_.clear();
    const char* keys[] = {"start", "intro", "about", "load"};
    const char* labels[] = {"开始游戏", "玩法介绍", "关于", "读取存档"};
    const sf::Color colors[] = {
        sf::Color(42, 108, 214), sf::Color(220, 48, 48), sf::Color(46, 168, 78), sf::Color(214, 164, 32)};
    float y = 176.0f;
    for (int i = 0; i < 4; ++i) {
        float width = 280.0f;
        float height = 56.0f;
        if (const auto* texture = assets_.ui(keys[i])) {
            const float scale = 0.58f;
            width = texture->getSize().x * scale;
            height = texture->getSize().y * scale;
        }
        const float x = (kWidth - width) / 2.0f;
        menuButtons_.push_back({{x, y, width, height}, labels[i], colors[i], keys[i]});
        y += height + 16.0f;
    }
}

void App::layoutHud() {
    hudButtons_ = {
        {{18, 14, 44, 44}, "返回", sf::Color(70, 70, 78), "back"},
        {{70, 14, 44, 44}, "保存", sf::Color(42, 108, 214), "save"},
    };
}

void App::layoutHumanCards() {
    humanCardBounds_.clear();
    const auto& hand = match_.player(kHumanIndex).hand;
    const int n = static_cast<int>(hand.size());
    if (n == 0) {
        return;
    }
    const float cardH = 210.0f * kHumanCardScale;
    const float cardW = cardH * 240.0f / 360.0f;
    const float maxWidth = 900.0f;
    float gap = 92.0f;
    if (n > 1) {
        gap = std::min(92.0f, (maxWidth - cardW) / static_cast<float>(n - 1));
    }
    const float total = cardW + gap * static_cast<float>(std::max(0, n - 1));
    float x = (kWidth - total) / 2.0f;
    const float y = 486.0f;
    for (int i = 0; i < n; ++i) {
        humanCardBounds_.push_back({x, y, cardW, cardH});
        x += gap;
    }
}

int App::hitHumanCard(sf::Vector2f point) const {
    for (int i = static_cast<int>(humanCardBounds_.size()) - 1; i >= 0; --i) {
        sf::FloatRect box = humanCardBounds_[i];
        if (hoverCard_ == i) {
            box.top -= 16.0f;
            box.height += 16.0f;
        }
        if (box.contains(point)) {
            return i;
        }
    }
    return -1;
}

bool App::humanChoosingColor() const {
    return overlay_ == Overlay::Color && match_.phase() == TurnPhase::ChooseColor;
}

bool App::humanCanDraw() const {
    if (screen_ != Screen::Game || overlay_ != Overlay::None) {
        return false;
    }
    if (match_.currentPlayer() != kHumanIndex || match_.phase() != TurnPhase::Play) {
        return false;
    }
    return match_.pendingDraw() > 0 || !match_.humanHasPlayableCard();
}

void App::showBanner(const std::string& text, float seconds) {
    banner_ = text;
    bannerTimer_ = seconds;
}

void App::startGame(std::uint32_t seed) {
    seed_ = seed;
    match_.start(seed);
    screen_ = Screen::Game;
    overlay_ = match_.phase() == TurnPhase::ChooseColor ? Overlay::Color : Overlay::None;
    aiTimer_ = 0.7f;
    banner_.clear();
    bannerTimer_ = 0.0f;
    stopCelebration();
    logInfo("开始新对局");
}

void App::loadGame() {
    SaveData data;
    std::string error;
    if (!readSaveFile(defaultSavePath(), data, error) || !match_.loadFrom(data, error)) {
        showBanner(error.empty() ? "没有可读取的存档" : error, 2.2f);
        logError(error);
        return;
    }
    screen_ = Screen::Game;
    overlay_ = Overlay::None;
    banner_.clear();
    bannerTimer_ = 0.0f;
    stopCelebration();
    if (match_.phase() == TurnPhase::ChooseColor && match_.currentPlayer() == kHumanIndex) {
        overlay_ = Overlay::Color;
    } else if (match_.phase() == TurnPhase::Finished) {
        overlay_ = Overlay::Result;
        if (match_.winner() == kHumanIndex) {
            beginCelebration();
        }
    }
    aiTimer_ = 0.7f;
    logInfo("读取存档成功");
}

void App::saveGame() {
    std::string error;
    if (!writeSaveFile(defaultSavePath(), captureSave(match_), error)) {
        showBanner(error);
        return;
    }
    showBanner("已保存", 1.6f);
}

void App::afterHumanAction() {
    if (match_.phase() == TurnPhase::ChooseColor) {
        overlay_ = Overlay::Color;
    } else if (match_.phase() == TurnPhase::Finished) {
        overlay_ = Overlay::Result;
        assets_.playWin();
        if (match_.winner() == kHumanIndex) {
            beginCelebration();
        }
    } else if (match_.phase() == TurnPhase::UnoCall) {
        assets_.playUno();
    }
    aiTimer_ = 0.75f;
}

void App::goToMenu() {
    screen_ = Screen::Menu;
    overlay_ = Overlay::None;
    banner_.clear();
    bannerTimer_ = 0.0f;
    stopCelebration();
}

void App::beginCelebration() {
    fireworks_.start(kWidth, kHeight);
}

void App::stopCelebration() {
    fireworks_.stop();
}

void App::playCardAt(int cardIndex) {
    auto result = match_.playCard(kHumanIndex, cardIndex);
    if (!result.ok) {
        showBanner(result.message, 1.5f);
        return;
    }
    const Card& top = match_.topCard();
    if (top.rank == Rank::Skip) {
        assets_.playSkip();
    } else if (top.rank == Rank::Reverse) {
        assets_.playReverse();
    } else if (top.rank == Rank::DrawTwo || top.rank == Rank::WildDrawFour) {
        assets_.playDraw();
    }
    maybeAnimate(top);
    afterHumanAction();
}

void App::drawFromPile() {
    auto result = match_.drawCard(kHumanIndex);
    if (!result.ok) {
        showBanner(result.message, 1.5f);
        return;
    }
    assets_.playDraw();
    afterHumanAction();
}

void App::passTurn() {
    if (match_.phase() == TurnPhase::AfterDraw && match_.currentPlayer() == kHumanIndex) {
        match_.passAfterDraw(kHumanIndex);
        afterHumanAction();
    }
}

void App::callUno() {
    if (match_.phase() == TurnPhase::UnoCall) {
        match_.callUno();
        afterHumanAction();
    }
}

void App::handleEvent(const sf::Event& event) {
    if (event.type == sf::Event::Closed) {
        window_.close();
        return;
    }

    if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Escape) {
            if (overlay_ == Overlay::Intro || overlay_ == Overlay::About) {
                overlay_ = Overlay::None;
            } else if (screen_ == Screen::Game && overlay_ != Overlay::Color && overlay_ != Overlay::Result) {
                goToMenu();
            }
            return;
        }
        if (screen_ == Screen::Game && overlay_ == Overlay::None) {
            if (event.key.code == sf::Keyboard::S) {
                assets_.playClick();
                saveGame();
            } else if (event.key.code == sf::Keyboard::U) {
                assets_.playClick();
                callUno();
            } else if (event.key.code == sf::Keyboard::Space) {
                assets_.playClick();
                if (match_.phase() == TurnPhase::AfterDraw) {
                    passTurn();
                } else if (humanCanDraw()) {
                    drawFromPile();
                }
            }
        }
        return;
    }

    if (event.type != sf::Event::MouseButtonPressed || event.mouseButton.button != sf::Mouse::Left) {
        return;
    }
    const sf::Vector2f point = mouse();

    if (screen_ == Screen::Menu) {
        if (overlay_ == Overlay::Intro || overlay_ == Overlay::About) {
            assets_.playClick();
            overlay_ = Overlay::None;
            return;
        }
        const int hit = hitButton(menuButtons_, point);
        if (hit < 0) {
            return;
        }
        assets_.playClick();
        if (hit == 0) {
            startGame(static_cast<std::uint32_t>(std::time(nullptr)));
        } else if (hit == 1) {
            overlay_ = Overlay::Intro;
        } else if (hit == 2) {
            overlay_ = Overlay::About;
        } else if (hit == 3) {
            loadGame();
        }
        return;
    }

    if (overlay_ == Overlay::Result) {
        const int hit = hitButton(resultButtons_, point);
        if (hit < 0) {
            return;
        }
        assets_.playClick();
        if (hit == 0) {
            startGame(seed_ + 1);
        } else {
            goToMenu();
        }
        return;
    }

    if (humanChoosingColor()) {
        const int hit = hitButton(colorButtons_, point);
        if (hit >= 0) {
            assets_.playClick();
            const Color colors[] = {Color::Red, Color::Yellow, Color::Green, Color::Blue};
            match_.chooseColor(colors[hit]);
            overlay_ = Overlay::None;
            afterHumanAction();
        }
        return;
    }

    const int hud = hitButton(hudButtons_, point);
    if (hud == 0) {
        assets_.playClick();
        goToMenu();
        return;
    }
    if (hud == 1) {
        assets_.playClick();
        saveGame();
        return;
    }
    if (unoButtonBounds_.contains(point) && match_.phase() == TurnPhase::UnoCall) {
        assets_.playClick();
        callUno();
        return;
    }
    if (passButtonBounds_.contains(point) && match_.phase() == TurnPhase::AfterDraw &&
        match_.currentPlayer() == kHumanIndex) {
        assets_.playClick();
        passTurn();
        return;
    }

    if (match_.phase() == TurnPhase::UnoCall) {
        return;
    }
    if (match_.currentPlayer() != kHumanIndex) {
        return;
    }

    layoutHumanCards();
    const int cardIndex = hitHumanCard(point);
    if (cardIndex >= 0) {
        assets_.playClick();
        playCardAt(cardIndex);
        return;
    }

    if (drawPileBounds_.contains(point)) {
        assets_.playClick();
        drawFromPile();
    }
}

void App::updateAi(float dt) {
    if (screen_ != Screen::Game || overlay_ == Overlay::Result) {
        return;
    }
    if (match_.phase() == TurnPhase::Finished) {
        overlay_ = Overlay::Result;
        return;
    }
    if (match_.phase() == TurnPhase::ChooseColor) {
        if (overlay_ != Overlay::Color && match_.currentPlayer() == kHumanIndex) {
            overlay_ = Overlay::Color;
        }
        if (match_.currentPlayer() != kHumanIndex) {
            overlay_ = Overlay::None;
            aiTimer_ -= dt;
            if (aiTimer_ <= 0.0f) {
                match_.chooseColor(chooseAiColor(match_, match_.currentPlayer()));
                aiTimer_ = 0.75f;
            }
        }
        return;
    }
    if (match_.currentPlayer() == kHumanIndex || match_.phase() == TurnPhase::UnoCall) {
        return;
    }

    aiTimer_ -= dt;
    if (aiTimer_ > 0.0f) {
        return;
    }

    const int current = match_.currentPlayer();
    const auto decision = chooseAiAction(match_, current);
    if (decision.type == AiDecision::Type::Play) {
        match_.playCardWithColor(current, decision.handIndex, decision.color);
        const Card& top = match_.topCard();
        if (top.rank == Rank::Skip) {
            assets_.playSkip();
        } else if (top.rank == Rank::Reverse) {
            assets_.playReverse();
        } else if (top.rank == Rank::DrawTwo || top.rank == Rank::WildDrawFour) {
            assets_.playDraw();
        }
        maybeAnimate(top);
    } else if (decision.type == AiDecision::Type::Pass) {
        match_.passAfterDraw(current);
    } else {
        match_.drawCard(current);
        assets_.playDraw();
    }
    aiTimer_ = 0.8f;
    if (match_.phase() == TurnPhase::Finished) {
        overlay_ = Overlay::Result;
        assets_.playWin();
        if (match_.winner() == kHumanIndex) {
            beginCelebration();
        }
    }
}

void App::update(float dt) {
    if (bannerTimer_ > 0.0f) {
        bannerTimer_ -= dt;
    }
    if (screen_ == Screen::Game) {
        match_.update(dt);
        if (match_.phase() == TurnPhase::UnoCall) {
            overlay_ = Overlay::None;
        }
        updateAi(dt);
        layoutHumanCards();
        hoverCard_ = hitHumanCard(mouse());
        if (hoverCard_ >= 0 && !match_.canHumanPlay(hoverCard_)) {
            hoverCard_ = -1;
        }
    } else {
        hoverCard_ = -1;
    }
    if (animating_) {
        animTimer_ += dt;
        const float frameTime = animKind_ == AnimKind::Skip ? 0.10f : 0.05f;
        if (animTimer_ >= frameTime) {
            animTimer_ = 0.0f;
            ++animFrame_;
            if (animFrame_ >= assets_.animFrameCount(animKind_)) {
                animating_ = false;
            }
        }
    }
    if (fireworks_.active()) {
        fireworks_.update(dt);
        if (fireworks_.consumeBursts() > 0) {
            assets_.playFirework();
        }
    }
    updateCursor();
}

void App::updateCursor() {
    if (screenshotMode_ || !hasHandCursor_ || !hasArrowCursor_) {
        return;
    }
    const auto point = mouse();
    bool hand = false;
    if (screen_ == Screen::Menu) {
        hand = overlay_ != Overlay::None || hitButton(menuButtons_, point) >= 0;
    } else if (overlay_ == Overlay::Result) {
        hand = hitButton(resultButtons_, point) >= 0;
    } else if (humanChoosingColor()) {
        hand = hitButton(colorButtons_, point) >= 0;
    } else {
        hand = hitButton(hudButtons_, point) >= 0 || unoButtonBounds_.contains(point) ||
               passButtonBounds_.contains(point) || hoverCard_ >= 0 ||
               (humanCanDraw() && drawPileBounds_.contains(point));
    }
    if (hand != cursorHand_) {
        window_.setMouseCursor(hand ? handCursor_ : arrowCursor_);
        cursorHand_ = hand;
    }
}

void App::drawButton(const Button& button, bool hover) {
    sf::RectangleShape shape({button.bounds.width, button.bounds.height});
    shape.setPosition(button.bounds.left, button.bounds.top);
    sf::Color color = button.color;
    if (hover) {
        color.r = static_cast<sf::Uint8>(std::min(255, color.r + 24));
        color.g = static_cast<sf::Uint8>(std::min(255, color.g + 24));
        color.b = static_cast<sf::Uint8>(std::min(255, color.b + 24));
    }
    shape.setFillColor(color);
    shape.setOutlineThickness(2);
    shape.setOutlineColor(sf::Color(255, 255, 255, 90));
    window_.draw(shape);

    auto text = makeText(assets_.font(), button.label, 22, sf::Color::White);
    centerOrigin(text);
    text.setPosition(button.bounds.left + button.bounds.width / 2.0f,
                     button.bounds.top + button.bounds.height / 2.0f);
    window_.draw(text);
}

void App::drawImageButton(const Button& button, bool hover) {
    const sf::Texture* texture = assets_.ui(button.textureKey);
    if (!texture) {
        drawButton(button, hover);
        return;
    }
    sf::Sprite sprite(*texture);
    const float scale = button.bounds.width / static_cast<float>(texture->getSize().x);
    const float drawScale = hover ? scale * 1.04f : scale;
    sprite.setScale(drawScale, drawScale);
    const float width = texture->getSize().x * drawScale;
    const float height = texture->getSize().y * drawScale;
    sprite.setPosition(button.bounds.left + (button.bounds.width - width) / 2.0f,
                       button.bounds.top + (button.bounds.height - height) / 2.0f);
    if (hover) {
        sprite.setColor(sf::Color(255, 255, 255, 255));
        sf::RectangleShape glow({width + 10.0f, height + 10.0f});
        glow.setPosition(sprite.getPosition().x - 5.0f, sprite.getPosition().y - 5.0f);
        glow.setFillColor(sf::Color(255, 255, 255, 28));
        window_.draw(glow);
    }
    window_.draw(sprite);
}

void App::drawIconButton(const Button& button, bool hover, const std::string& caption) {
    const sf::Texture* texture = assets_.ui(button.textureKey);
    drawPlate(window_, {button.bounds.left - 4.0f, button.bounds.top - 4.0f, button.bounds.width + 8.0f,
                        button.bounds.height + 22.0f},
              sf::Color(0, 0, 0, hover ? 150 : 110));
    if (texture) {
        sf::Sprite sprite(*texture);
        const float scale = button.bounds.width / static_cast<float>(texture->getSize().x);
        sprite.setScale(scale, scale);
        sprite.setPosition(button.bounds.left, button.bounds.top);
        if (hover) {
            sprite.setColor(sf::Color(255, 255, 230));
        }
        window_.draw(sprite);
    } else {
        drawButton(button, hover);
    }
    auto text = makeText(assets_.font(), caption, 14, sf::Color::White);
    centerOrigin(text);
    text.setPosition(button.bounds.left + button.bounds.width / 2.0f, button.bounds.top + button.bounds.height + 10.0f);
    window_.draw(text);
}

void App::drawCard(const Card& card, sf::Vector2f pos, float scale, bool highlight, bool dim) {
    const sf::Texture& texture = assets_.cardTexture(card, match_.currentColor());
    sf::Sprite sprite(texture);
    const float fit = (210.0f * scale) / static_cast<float>(texture.getSize().y);
    sprite.setScale(fit, fit);
    sprite.setPosition(pos);
    if (dim) {
        sprite.setColor(sf::Color(150, 150, 150, 230));
    }
    if (highlight) {
        sf::RectangleShape glow({sprite.getGlobalBounds().width + 8, sprite.getGlobalBounds().height + 8});
        glow.setPosition(pos.x - 4, pos.y - 4);
        glow.setFillColor(sf::Color::Transparent);
        glow.setOutlineThickness(3);
        glow.setOutlineColor(sf::Color(255, 230, 90));
        window_.draw(glow);
    }
    window_.draw(sprite);
}

void App::drawBack(sf::Vector2f pos, float scale, float rotation) {
    const sf::Texture& texture = assets_.cardBack();
    sf::Sprite sprite(texture);
    const float fit = (210.0f * scale) / static_cast<float>(texture.getSize().y);
    sprite.setScale(fit, fit);
    sprite.setRotation(rotation);
    sprite.setPosition(pos);
    window_.draw(sprite);
}

void App::startAnimation(AnimKind kind) {
    if (assets_.animFrameCount(kind) <= 0) {
        return;
    }
    animating_ = true;
    animKind_ = kind;
    animFrame_ = 0;
    animTimer_ = 0.0f;
}

void App::maybeAnimate(const Card& card) {
    if (card.rank == Rank::Skip) {
        startAnimation(AnimKind::Skip);
    } else if (card.rank == Rank::Reverse) {
        startAnimation(AnimKind::Reverse);
    } else if (card.rank == Rank::DrawTwo) {
        startAnimation(AnimKind::DrawTwo);
    } else if (card.rank == Rank::WildDrawFour) {
        startAnimation(AnimKind::DrawFour);
    } else if (card.rank == Rank::Wild) {
        startAnimation(AnimKind::ColorChange);
    }
}

void App::drawAnimation() {
    if (!animating_) {
        return;
    }
    const sf::Texture* texture = assets_.animFrame(animKind_, animFrame_);
    if (!texture) {
        return;
    }
    sf::Sprite sprite(*texture);
    sprite.setTextureRect(assets_.animFrameRect(animKind_, animFrame_));
    const auto rect = sprite.getTextureRect();
    sprite.setOrigin(rect.width / 2.0f, rect.height / 2.0f);
    sprite.setPosition(kWidth / 2.0f, kHeight / 2.0f - 24.0f);
    window_.draw(sprite);
}

void App::drawMenu() {
    if (const auto* bg = assets_.optionalBackground("menu")) {
        sf::Sprite sprite(*bg);
        sprite.setScale(kWidth / sprite.getLocalBounds().width, kHeight / sprite.getLocalBounds().height);
        window_.draw(sprite);
        sf::RectangleShape dim({static_cast<float>(kWidth), static_cast<float>(kHeight)});
        dim.setFillColor(sf::Color(0, 0, 0, 36));
        window_.draw(dim);
    } else {
        window_.clear(sf::Color(168, 28, 36));
    }

    const auto point = mouse();
    for (const auto& button : menuButtons_) {
        drawImageButton(button, button.bounds.contains(point) && overlay_ == Overlay::None);
    }

    auto hint = makeText(assets_.font(), "点击按钮开始  ·  Esc 关闭说明", 16, sf::Color(255, 236, 210));
    centerOrigin(hint);
    hint.setPosition(kWidth / 2.0f, 612);
    window_.draw(hint);

    if (bannerTimer_ > 0.0f && !banner_.empty()) {
        drawBanner();
    }
}

void App::drawSeat(int index, sf::Vector2f namePos, const char* arrowKey) {
    const auto& player = match_.player(index);
    std::string label = player.name + "  " + std::to_string(player.hand.size()) + " 张";
    const bool active = match_.currentPlayer() == index && match_.phase() != TurnPhase::Finished;
    auto text = makeText(assets_.font(), label, 18, active ? sf::Color(255, 236, 140) : sf::Color::White);
    const auto bounds = text.getLocalBounds();
    sf::FloatRect plate{namePos.x - 8.0f, namePos.y - 4.0f, bounds.width + 18.0f, bounds.height + 12.0f};
    drawPlate(window_, plate, sf::Color(0, 0, 0, active ? 170 : 120),
              active ? sf::Color(255, 220, 90, 180) : sf::Color(255, 255, 255, 40));
    text.setPosition(namePos);
    window_.draw(text);

    if (active) {
        if (const auto* arrow = assets_.ui(arrowKey)) {
            sf::Sprite sprite(*arrow);
            sprite.setScale(0.7f, 0.7f);
            sprite.setPosition(plate.left + plate.width + 6.0f, plate.top + 2.0f);
            window_.draw(sprite);
        }
    }
    if (player.hand.size() == 1) {
        if (const auto* bubble = assets_.unoBubble()) {
            sf::Sprite sprite(*bubble);
            sprite.setScale(0.22f, 0.22f);
            sprite.setPosition(plate.left, plate.top + plate.height + 4.0f);
            window_.draw(sprite);
        }
    }
}

void App::drawHands() {
    const int leftCount = static_cast<int>(match_.player(1).hand.size());
    const int rightCount = static_cast<int>(match_.player(3).hand.size());
    const float sideCardH = 210.0f * kSideCardScale;
    const float leftTop = 162.0f;
    const float sideBottom = 468.0f;
    auto sideGapFor = [&](int count) {
        if (count <= 1) {
            return 15.0f;
        }
        return std::min(15.0f, (sideBottom - leftTop - sideCardH) / static_cast<float>(count - 1));
    };
    const float leftGap = sideGapFor(leftCount);
    const float rightGap = sideGapFor(rightCount);
    for (int i = 0; i < leftCount; ++i) {
        drawBack({22.0f, leftTop + i * leftGap}, kSideCardScale, 0);
    }
    const int topCount = static_cast<int>(match_.player(2).hand.size());
    const float topGap = topCount > 12 ? 18.0f : 24.0f;
    const float topCardW = sideCardH * 240.0f / 360.0f;
    const float topWidth = topCardW + topGap * static_cast<float>(std::max(0, topCount - 1));
    float topX = (kWidth - topWidth) / 2.0f;
    for (int i = 0; i < topCount; ++i) {
        drawBack({topX + i * topGap, 96.0f}, kSideCardScale, 0);
    }
    for (int i = 0; i < rightCount; ++i) {
        drawBack({kWidth - 70.0f, leftTop + i * rightGap}, kSideCardScale, 0);
    }

    drawSeat(1, {22, 128}, "left");
    drawSeat(2, {kWidth / 2.0f - 54.0f, 68}, "up");
    drawSeat(3, {kWidth - 128.0f, 128}, "right");
    drawSeat(0, {22, 452}, "down");

    layoutHumanCards();
    const bool humanTurn = match_.currentPlayer() == kHumanIndex &&
                           (match_.phase() == TurnPhase::Play || match_.phase() == TurnPhase::AfterDraw);
    for (int i = 0; i < static_cast<int>(match_.player(0).hand.size()); ++i) {
        const auto& box = humanCardBounds_[i];
        const bool playable = match_.canHumanPlay(i);
        const bool hover = hoverCard_ == i;
        const float y = box.top - (hover ? 16.0f : 0.0f);
        drawCard(match_.player(0).hand[i], {box.left, y}, kHumanCardScale, playable, humanTurn && !playable);
    }
}

void App::drawCenter() {
    const float cardH = 210.0f * kCenterCardScale;
    const float cardW = cardH * 240.0f / 360.0f;
    const sf::Vector2f drawPos{448.0f, 248.0f};
    const sf::Vector2f discardPos{648.0f, 248.0f};
    drawPileBounds_ = {drawPos.x, drawPos.y, cardW, cardH};

    const bool canDraw = humanCanDraw();
    if (canDraw) {
        sf::RectangleShape glow({cardW + 10.0f, cardH + 10.0f});
        glow.setPosition(drawPos.x - 5.0f, drawPos.y - 5.0f);
        glow.setFillColor(sf::Color::Transparent);
        glow.setOutlineThickness(3);
        glow.setOutlineColor(sf::Color(255, 230, 90, 220));
        window_.draw(glow);
    }
    drawBack(drawPos, kCenterCardScale, 0);

    auto pile = makeText(assets_.font(), "摸牌 " + std::to_string(match_.deck().drawCount()), 16, sf::Color::White);
    const auto pileBounds = pile.getLocalBounds();
    drawPlate(window_, {drawPos.x, drawPos.y + cardH + 8.0f, std::max(86.0f, pileBounds.width + 16.0f), 24.0f},
              sf::Color(0, 0, 0, 140));
    pile.setPosition(drawPos.x + 8.0f, drawPos.y + cardH + 10.0f);
    window_.draw(pile);

    drawCard(match_.topCard(), discardPos, kCenterCardScale, false, false);

    const float chipX = 568.0f;
    const float chipY = 292.0f;
    if (const auto* chipTex = assets_.colorChip(match_.currentColor())) {
        sf::Sprite chip(*chipTex);
        chip.setScale(0.9f, 0.9f);
        chip.setPosition(chipX, chipY);
        window_.draw(chip);
    } else {
        sf::CircleShape chip(18);
        chip.setFillColor(toSfColor(match_.currentColor()));
        chip.setOutlineThickness(3);
        chip.setOutlineColor(sf::Color::White);
        chip.setPosition(chipX, chipY);
        window_.draw(chip);
    }

    auto color = makeText(assets_.font(), colorName(match_.currentColor()), 16, sf::Color::White);
    centerOrigin(color);
    drawPlate(window_, {chipX - 8.0f, chipY + 48.0f, 60.0f, 24.0f}, sf::Color(0, 0, 0, 140));
    color.setPosition(chipX + 22.0f, chipY + 60.0f);
    window_.draw(color);

    const char* dirKey = match_.direction() == 1 ? "right" : "left";
    drawPlate(window_, {528.0f, 412.0f, 124.0f, 30.0f}, sf::Color(0, 0, 0, 150));
    if (const auto* arrow = assets_.ui(dirKey)) {
        sf::Sprite sprite(*arrow);
        sprite.setScale(0.7f, 0.7f);
        sprite.setPosition(536.0f, 416.0f);
        window_.draw(sprite);
    }
    auto dir = makeText(assets_.font(), match_.direction() == 1 ? "顺时针" : "逆时针", 16, sf::Color::White);
    dir.setPosition(564.0f, 417.0f);
    window_.draw(dir);

    if (match_.pendingDraw() > 0) {
        auto pending = makeText(assets_.font(), "待摸 +" + std::to_string(match_.pendingDraw()), 18, sf::Color(255, 220, 120));
        const auto pendingBounds = pending.getLocalBounds();
        const float pendingW = pendingBounds.width + 20.0f;
        drawPlate(window_, {(kWidth - pendingW) / 2.0f, 176.0f, pendingW, 26.0f}, sf::Color(0, 0, 0, 160));
        centerOrigin(pending);
        pending.setPosition(kWidth / 2.0f, 189.0f);
        window_.draw(pending);
    }
}

void App::drawHud() {
    const auto point = mouse();
    drawIconButton(hudButtons_[0], hudButtons_[0].bounds.contains(point), "返回");
    drawIconButton(hudButtons_[1], hudButtons_[1].bounds.contains(point), "保存");

    unsigned statusSize = 20;
    auto status = makeText(assets_.font(), match_.status(), statusSize, sf::Color::White);
    while (status.getLocalBounds().width > 680.0f && statusSize > 14) {
        --statusSize;
        status = makeText(assets_.font(), match_.status(), statusSize, sf::Color::White);
    }
    const auto statusBounds = status.getLocalBounds();
    const float statusW = std::min(720.0f, statusBounds.width + 28.0f);
    drawPlate(window_, {(kWidth - statusW) / 2.0f, 16.0f, statusW, 34.0f}, sf::Color(0, 0, 0, 150));
    centerOrigin(status);
    status.setPosition(kWidth / 2.0f, 33.0f);
    window_.draw(status);

    unoButtonBounds_ = {};
    passButtonBounds_ = {};
    if (match_.phase() == TurnPhase::UnoCall) {
        unoButtonBounds_ = {1048.0f, 14.0f, 56.0f, 56.0f};
        const bool hover = unoButtonBounds_.contains(point);
        drawPlate(window_, {1040.0f, 10.0f, 120.0f, 78.0f}, sf::Color(0, 0, 0, hover ? 170 : 130),
                  sf::Color(255, 220, 90, 180));
        if (const auto* texture = assets_.ui("unoButton")) {
            sf::Sprite sprite(*texture);
            const float scale = 56.0f / static_cast<float>(texture->getSize().x);
            sprite.setScale(scale, scale);
            sprite.setPosition(unoButtonBounds_.left, unoButtonBounds_.top);
            window_.draw(sprite);
        }
        auto label = makeText(assets_.font(), "叫 UNO", 16, sf::Color(255, 236, 140));
        label.setPosition(1102.0f, 22.0f);
        window_.draw(label);
        auto timer = makeText(assets_.font(),
                              std::to_string(std::max(0, static_cast<int>(std::ceil(match_.unoTimer())))) + " 秒", 16,
                              sf::Color::White);
        timer.setPosition(1102.0f, 44.0f);
        window_.draw(timer);
    }
    if (match_.phase() == TurnPhase::AfterDraw && match_.currentPlayer() == kHumanIndex) {
        passButtonBounds_ = {1018.0f, 16.0f, 140.0f, 40.0f};
        drawButton({passButtonBounds_, "跳过出牌", sf::Color(70, 70, 78), ""}, passButtonBounds_.contains(point));
    }

    drawBanner();
}

void App::drawBanner() {
    if (bannerTimer_ <= 0.0f || banner_.empty()) {
        return;
    }
    auto banner = makeText(assets_.font(), banner_, 18, sf::Color(255, 230, 120));
    const auto bounds = banner.getLocalBounds();
    const float width = bounds.width + 28.0f;
    const float x = (kWidth - width) / 2.0f;
    const float y = screen_ == Screen::Menu ? 128.0f : 448.0f;
    drawPlate(window_, {x, y, width, 30.0f}, sf::Color(20, 40, 28, 220), sf::Color(255, 230, 120, 80));
    banner.setPosition(x + 14.0f, y + 4.0f);
    window_.draw(banner);
}

void App::drawDialog(const std::string& title, const std::string& body) {
    sf::RectangleShape dim({static_cast<float>(kWidth), static_cast<float>(kHeight)});
    dim.setFillColor(sf::Color(0, 0, 0, 160));
    window_.draw(dim);

    drawPlate(window_, {190.0f, 118.0f, 800.0f, 400.0f}, sf::Color(24, 26, 34, 235), sf::Color(255, 255, 255, 70));

    auto titleText = makeText(assets_.font(), title, 32, sf::Color::White);
    titleText.setPosition(230.0f, 146.0f);
    window_.draw(titleText);

    auto bodyText = makeText(assets_.font(), body, 20, sf::Color(230, 230, 230));
    bodyText.setPosition(230.0f, 204.0f);
    window_.draw(bodyText);

    auto hint = makeText(assets_.font(), "点击任意处或按 Esc 关闭", 18, sf::Color(180, 180, 180));
    hint.setPosition(230.0f, 470.0f);
    window_.draw(hint);
}

void App::drawColorPicker() {
    sf::RectangleShape dim({static_cast<float>(kWidth), static_cast<float>(kHeight)});
    dim.setFillColor(sf::Color(0, 0, 0, 150));
    window_.draw(dim);

    const float panelW = 560.0f;
    const float panelH = 260.0f;
    const float panelX = (kWidth - panelW) / 2.0f;
    const float panelY = 188.0f;
    if (const auto* dialog = assets_.ui("dialog")) {
        sf::Sprite sprite(*dialog);
        sprite.setScale(panelW / static_cast<float>(dialog->getSize().x), panelH / static_cast<float>(dialog->getSize().y));
        sprite.setPosition(panelX, panelY);
        window_.draw(sprite);
    } else {
        drawPlate(window_, {panelX, panelY, panelW, panelH}, sf::Color(24, 24, 30, 240));
        auto title = makeText(assets_.font(), "选个颜色吧", 30, sf::Color::White);
        centerOrigin(title);
        title.setPosition(kWidth / 2.0f, panelY + 48.0f);
        window_.draw(title);
    }

    const auto point = mouse();
    const Color colors[] = {Color::Red, Color::Yellow, Color::Green, Color::Blue};
    const float chip = 72.0f;
    const float gap = 28.0f;
    const float total = chip * 4.0f + gap * 3.0f;
    float x = (kWidth - total) / 2.0f;
    const float y = panelY + 128.0f;
    for (int i = 0; i < 4; ++i) {
        colorButtons_[i].bounds = {x, y, chip, chip};
        const bool hover = colorButtons_[i].bounds.contains(point);
        if (hover) {
            sf::CircleShape ring(chip / 2.0f + 6.0f);
            ring.setPosition(x - 6.0f, y - 6.0f);
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineThickness(3);
            ring.setOutlineColor(sf::Color::White);
            window_.draw(ring);
        }
        if (const auto* chipTex = assets_.colorChip(colors[i])) {
            sf::Sprite sprite(*chipTex);
            const float scale = chip / static_cast<float>(chipTex->getSize().x);
            sprite.setScale(scale, scale);
            sprite.setPosition(x, y);
            window_.draw(sprite);
        } else {
            drawButton(colorButtons_[i], hover);
        }
        x += chip + gap;
    }
}

void App::drawResult() {
    const bool win = match_.winner() == kHumanIndex;
    sf::RectangleShape dim({static_cast<float>(kWidth), static_cast<float>(kHeight)});
    dim.setFillColor(win ? sf::Color(4, 8, 22, 188) : sf::Color(0, 0, 0, 170));
    window_.draw(dim);
    if (win) {
        fireworks_.draw(window_);
        drawPlate(window_, {360.0f, 214.0f, 460.0f, 250.0f}, sf::Color(18, 20, 30, 220), sf::Color(255, 230, 140, 90));
    } else {
        drawPlate(window_, {310.0f, 176.0f, 560.0f, 300.0f}, sf::Color(24, 26, 34, 235), sf::Color(255, 255, 255, 70));
    }
    auto title = makeText(assets_.font(), win ? "你赢了" : "你输了", 48, sf::Color::White);
    centerOrigin(title);
    title.setPosition(kWidth / 2.0f, win ? 268.0f : 236.0f);
    window_.draw(title);
    auto detail = makeText(assets_.font(), win ? "为你献上礼花" : match_.status(), 22, sf::Color(230, 230, 230));
    centerOrigin(detail);
    detail.setPosition(kWidth / 2.0f, win ? 322.0f : 300.0f);
    window_.draw(detail);
    const auto point = mouse();
    for (const auto& button : resultButtons_) {
        drawButton(button, button.bounds.contains(point));
    }
}

void App::drawGame() {
    if (const auto* bg = assets_.optionalBackground("table")) {
        sf::Sprite sprite(*bg);
        sprite.setScale(kWidth / sprite.getLocalBounds().width, kHeight / sprite.getLocalBounds().height);
        window_.draw(sprite);
        sf::RectangleShape dim({static_cast<float>(kWidth), static_cast<float>(kHeight)});
        dim.setFillColor(sf::Color(0, 20, 10, 28));
        window_.draw(dim);
    } else {
        window_.clear(sf::Color(18, 92, 52));
    }
    drawHands();
    drawCenter();
    drawHud();
    drawAnimation();
    if (humanChoosingColor()) {
        drawColorPicker();
    }
    if (overlay_ == Overlay::Result || match_.phase() == TurnPhase::Finished) {
        drawResult();
    }
}

void App::render() {
    window_.clear(sf::Color(20, 20, 24));
    if (screen_ == Screen::Menu) {
        drawMenu();
        if (overlay_ == Overlay::Intro) {
            drawDialog("玩法介绍",
                       "最先出完手牌的人获胜。\n"
                       "出牌必须与上一张颜色或点数相同。\n"
                       "功能牌：跳过、反转、+2、变色、+4。\n"
                       "+2 可以叠加；无法叠加时摸走累计张数。\n"
                       "没有合法手牌时才能摸牌。\n"
                       "摸到能出的牌可以立刻打出，或按空格跳过。\n"
                       "只剩一张牌时必须喊 UNO，否则罚摸两张。");
        } else if (overlay_ == Overlay::About) {
            drawDialog("关于",
                       "UNO 重构版\n使用 SFML 与 C++\n本地对战：你对阵三名电脑。\n"
                       "快捷键：S 保存，U 叫 UNO，空格摸牌或跳过，Esc 返回。\n"
                       "存档路径：saves/uno-save.txt");
        }
    } else {
        drawGame();
    }
    window_.display();
}

bool App::saveScreenshot(const std::string& name) {
    sf::Texture texture;
    texture.create(window_.getSize().x, window_.getSize().y);
    texture.update(window_);
    const auto path = std::filesystem::path(screenshotDir_) / name;
    const bool ok = texture.copyToImage().saveToFile(path.string());
    if (ok) {
        logInfo("截图 " + path.string());
    } else {
        logError("截图失败 " + path.string());
    }
    return ok;
}

}  // namespace uno
