#include "App.hpp"

#include "Ai.hpp"
#include "Log.hpp"
#include "Save.hpp"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <sstream>

namespace uno {
namespace {

constexpr unsigned kWidth = 1180;
constexpr unsigned kHeight = 640;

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

}  // namespace

App::App(bool screenshotMode, std::string screenshotDir)
    : window_(sf::VideoMode(kWidth, kHeight), "UNO", sf::Style::Close),
      screenshotMode_(screenshotMode),
      screenshotDir_(std::move(screenshotDir)) {
    window_.setFramerateLimit(60);
    window_.setPosition({40, 36});
    if (!assets_.load()) {
        throw std::runtime_error("资源初始化失败");
    }
    if (assets_.hasMusic()) {
        assets_.music().play();
    }

    menuButtons_ = {
        {{440, 230, 300, 54}, "开始游戏", sf::Color(42, 108, 214)},
        {{440, 296, 300, 54}, "玩法介绍", sf::Color(220, 48, 48)},
        {{440, 362, 300, 54}, "关于", sf::Color(46, 168, 78)},
        {{440, 428, 300, 54}, "读取存档", sf::Color(214, 164, 32)},
    };
    hudButtons_ = {
        {{24, 16, 110, 40}, "返回", sf::Color(70, 70, 78)},
        {{148, 16, 110, 40}, "保存", sf::Color(42, 108, 214)},
        {{860, 16, 140, 40}, "叫 UNO", sf::Color(196, 32, 42)},
        {{1012, 16, 144, 40}, "跳过出牌", sf::Color(70, 70, 78)},
    };
    colorButtons_ = {
        {{380, 310, 90, 90}, "红", toSfColor(Color::Red)},
        {{490, 310, 90, 90}, "黄", toSfColor(Color::Yellow)},
        {{600, 310, 90, 90}, "绿", toSfColor(Color::Green)},
        {{710, 310, 90, 90}, "蓝", toSfColor(Color::Blue)},
    };
    resultButtons_ = {
        {{380, 400, 180, 52}, "再来一局", sf::Color(42, 108, 214)},
        {{620, 400, 180, 52}, "回到菜单", sf::Color(70, 70, 78)},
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

void App::layoutHumanCards() {
    humanCardBounds_.clear();
    const auto& hand = match_.player(kHumanIndex).hand;
    const int n = static_cast<int>(hand.size());
    if (n == 0) {
        return;
    }
    const float cardW = 84.0f;
    const float cardH = 126.0f;
    const float maxWidth = 860.0f;
    float gap = 90.0f;
    if (n > 1) {
        gap = std::min(90.0f, (maxWidth - cardW) / static_cast<float>(n - 1));
    }
    const float total = cardW + gap * static_cast<float>(std::max(0, n - 1));
    float x = (kWidth - total) / 2.0f;
    const float y = 500.0f;
    for (int i = 0; i < n; ++i) {
        humanCardBounds_.push_back({x, y, cardW, cardH});
        x += gap;
    }
}

int App::hitHumanCard(sf::Vector2f point) const {
    for (int i = static_cast<int>(humanCardBounds_.size()) - 1; i >= 0; --i) {
        if (humanCardBounds_[i].contains(point)) {
            return i;
        }
    }
    return -1;
}

void App::startGame(std::uint32_t seed) {
    seed_ = seed;
    match_.start(seed);
    screen_ = Screen::Game;
    overlay_ = match_.phase() == TurnPhase::ChooseColor ? Overlay::Color : Overlay::None;
    aiTimer_ = 0.7f;
    banner_.clear();
    bannerTimer_ = 0.0f;
    logInfo("开始新对局");
}

void App::loadGame() {
    SaveData data;
    std::string error;
    if (!readSaveFile(defaultSavePath(), data, error) || !match_.loadFrom(data, error)) {
        overlay_ = Overlay::About;
        banner_ = error;
        logError(error);
        return;
    }
    screen_ = Screen::Game;
    overlay_ = Overlay::None;
    banner_.clear();
    bannerTimer_ = 0.0f;
    if (match_.phase() == TurnPhase::ChooseColor) {
        overlay_ = Overlay::Color;
    } else if (match_.phase() == TurnPhase::Finished) {
        overlay_ = Overlay::Result;
    }
    aiTimer_ = 0.7f;
    logInfo("读取存档成功");
}

void App::saveGame() {
    std::string error;
    if (!writeSaveFile(defaultSavePath(), captureSave(match_), error)) {
        banner_ = error;
        bannerTimer_ = 2.0f;
        return;
    }
    banner_ = "已保存到 " + defaultSavePath();
    bannerTimer_ = 2.0f;
}

void App::afterHumanAction() {
    if (match_.phase() == TurnPhase::ChooseColor) {
        overlay_ = Overlay::Color;
    } else if (match_.phase() == TurnPhase::Finished) {
        overlay_ = Overlay::Result;
        assets_.playWin();
    } else if (match_.phase() == TurnPhase::UnoCall) {
        assets_.playUno();
    }
    aiTimer_ = 0.75f;
}

void App::handleEvent(const sf::Event& event) {
    if (event.type == sf::Event::Closed) {
        window_.close();
        return;
    }
    if (event.type != sf::Event::MouseButtonPressed || event.mouseButton.button != sf::Mouse::Left) {
        return;
    }
    const sf::Vector2f point = mouse();
    assets_.playClick();

    if (screen_ == Screen::Menu) {
        if (overlay_ == Overlay::Intro || overlay_ == Overlay::About) {
            overlay_ = Overlay::None;
            return;
        }
        const int hit = hitButton(menuButtons_, point);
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
        if (hit == 0) {
            startGame(seed_ + 1);
        } else if (hit == 1) {
            screen_ = Screen::Menu;
            overlay_ = Overlay::None;
        }
        return;
    }

    if (overlay_ == Overlay::Color || match_.phase() == TurnPhase::ChooseColor) {
        const int hit = hitButton(colorButtons_, point);
        if (hit >= 0) {
            const Color colors[] = {Color::Red, Color::Yellow, Color::Green, Color::Blue};
            match_.chooseColor(colors[hit]);
            overlay_ = Overlay::None;
            afterHumanAction();
        }
        return;
    }

    const int hud = hitButton(hudButtons_, point);
    if (hud == 0) {
        screen_ = Screen::Menu;
        overlay_ = Overlay::None;
        banner_.clear();
        bannerTimer_ = 0.0f;
        return;
    }
    if (hud == 1) {
        saveGame();
        return;
    }
    if (hud == 2 && match_.phase() == TurnPhase::UnoCall) {
        match_.callUno();
        afterHumanAction();
        return;
    }
    if (hud == 3 && match_.phase() == TurnPhase::AfterDraw && match_.currentPlayer() == kHumanIndex) {
        match_.passAfterDraw(kHumanIndex);
        afterHumanAction();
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
        auto result = match_.playCard(kHumanIndex, cardIndex);
        if (!result.ok) {
            banner_ = result.message;
            bannerTimer_ = 1.6f;
        } else {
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
        return;
    }

    const sf::FloatRect drawPile(455, 250, 90, 135);
    if (drawPile.contains(point)) {
        auto result = match_.drawCard(kHumanIndex);
        if (!result.ok) {
            banner_ = result.message;
            bannerTimer_ = 1.6f;
        } else {
            assets_.playDraw();
            afterHumanAction();
        }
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
        if (match_.currentPlayer() != kHumanIndex && match_.player(match_.currentPlayer()).human == false) {
            // Color choice belongs to the player who just played the wild card.
        }
        if (overlay_ != Overlay::Color && match_.currentPlayer() == kHumanIndex) {
            overlay_ = Overlay::Color;
        }
        if (match_.currentPlayer() != kHumanIndex) {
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
    shape.setOutlineColor(sf::Color(255, 255, 255, 80));
    window_.draw(shape);

    auto text = makeText(assets_.font(), button.label, 24, sf::Color::White);
    centerOrigin(text);
    text.setPosition(button.bounds.left + button.bounds.width / 2.0f,
                     button.bounds.top + button.bounds.height / 2.0f);
    window_.draw(text);
}

void App::drawCard(const Card& card, sf::Vector2f pos, float scale, bool highlight) {
    const sf::Texture& texture = assets_.cardTexture(card, match_.currentColor());
    sf::Sprite sprite(texture);
    const float fit = (210.0f * scale) / static_cast<float>(texture.getSize().y);
    sprite.setScale(fit, fit);
    sprite.setPosition(pos);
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
    sprite.setPosition(kWidth / 2.0f, kHeight / 2.0f - 20.0f);
    window_.draw(sprite);
}

void App::drawMenu() {
    if (const auto* bg = assets_.optionalBackground("menu")) {
        sf::Sprite sprite(*bg);
        sprite.setScale(kWidth / sprite.getLocalBounds().width, kHeight / sprite.getLocalBounds().height);
        window_.draw(sprite);
        sf::RectangleShape dim({static_cast<float>(kWidth), static_cast<float>(kHeight)});
        dim.setFillColor(sf::Color(0, 0, 0, 50));
        window_.draw(dim);
    } else {
        window_.clear(sf::Color(168, 28, 36));
        sf::CircleShape sun(200);
        sun.setFillColor(sf::Color(242, 196, 36, 70));
        sun.setPosition(390, 20);
        window_.draw(sun);
        const Card deco[] = {
            {Color::Red, Rank::N7}, {Color::Yellow, Rank::Skip}, {Color::Green, Rank::Reverse},
            {Color::Blue, Rank::DrawTwo}, {Color::Wild, Rank::Wild},
        };
        const sf::Vector2f spots[] = {{70, 70}, {980, 70}, {90, 430}, {960, 430}, {70, 250}};
        for (int i = 0; i < 5; ++i) {
            drawCard(deco[i], spots[i], 0.7f, false);
        }
    }

    auto title = makeText(assets_.font(), "UNO", 84, sf::Color::White);
    centerOrigin(title);
    title.setPosition(kWidth / 2.0f, 108);
    window_.draw(title);

    auto subtitle = makeText(assets_.font(), "本地对战  ·  你对阵三名电脑", 22, sf::Color(255, 236, 210));
    centerOrigin(subtitle);
    subtitle.setPosition(kWidth / 2.0f, 176);
    window_.draw(subtitle);

    const auto point = mouse();
    for (const auto& button : menuButtons_) {
        drawButton(button, button.bounds.contains(point));
    }
}

void App::drawHands() {
    const float backScale = 0.34f;
    const int leftCount = static_cast<int>(match_.player(1).hand.size());
    const int rightCount = static_cast<int>(match_.player(3).hand.size());
    const float sideGap = 16.0f;
    // Left AI: keep the whole stack inside the window.
    for (int i = 0; i < leftCount; ++i) {
        drawBack({28.0f, 150.0f + i * sideGap}, backScale, 0);
    }
    // Top AI
    const int topCount = static_cast<int>(match_.player(2).hand.size());
    const float topGap = 26.0f;
    const float topWidth = 48.0f + topGap * static_cast<float>(std::max(0, topCount - 1));
    float topX = (kWidth - topWidth) / 2.0f;
    for (int i = 0; i < topCount; ++i) {
        drawBack({topX + i * topGap, 64}, backScale, 0);
    }
    // Right AI
    for (int i = 0; i < rightCount; ++i) {
        drawBack({kWidth - 76.0f, 150.0f + i * sideGap}, backScale, 0);
    }

    auto nameAt = [&](int index, sf::Vector2f pos) {
        std::string label = match_.player(index).name + "  " + std::to_string(match_.player(index).hand.size()) + " 张";
        if (match_.currentPlayer() == index && match_.phase() != TurnPhase::Finished) {
            label += "  <";
        }
        auto text = makeText(assets_.font(), label, 20, sf::Color::White);
        const auto bounds = text.getLocalBounds();
        sf::RectangleShape plate({bounds.width + 12.0f, bounds.height + 10.0f});
        plate.setPosition(pos.x - 4.0f, pos.y - 2.0f);
        plate.setFillColor(sf::Color(0, 0, 0, 120));
        window_.draw(plate);
        text.setPosition(pos);
        window_.draw(text);
    };
    nameAt(1, {28, 118});
    nameAt(2, {kWidth / 2.0f - 50.0f, 38});
    nameAt(3, {kWidth - 130.0f, 118});
    nameAt(0, {28, 468});

    layoutHumanCards();
    for (int i = 0; i < static_cast<int>(match_.player(0).hand.size()); ++i) {
        const auto& box = humanCardBounds_[i];
        const bool playable = match_.canHumanPlay(i);
        const bool hover = hoverCard_ == i;
        const float y = box.top - (hover || playable ? 12.0f : 0.0f);
        drawCard(match_.player(0).hand[i], {box.left, y}, 0.6f, playable);
    }
}

void App::drawCenter() {
    drawBack({455, 250}, 0.64f, 0);
    auto pile = makeText(assets_.font(), "摸牌 " + std::to_string(match_.deck().drawCount()), 18, sf::Color::White);
    sf::RectangleShape pilePlate({78, 26});
    pilePlate.setPosition(451, 386);
    pilePlate.setFillColor(sf::Color(0, 0, 0, 120));
    window_.draw(pilePlate);
    pile.setPosition(455, 388);
    window_.draw(pile);

    drawCard(match_.topCard(), {635, 250}, 0.64f, false);

    if (const auto* chipTex = assets_.colorChip(match_.currentColor())) {
        sf::Sprite chip(*chipTex);
        chip.setPosition(572, 228);
        window_.draw(chip);
    } else {
        sf::CircleShape chip(18);
        chip.setFillColor(toSfColor(match_.currentColor()));
        chip.setOutlineThickness(3);
        chip.setOutlineColor(sf::Color::White);
        chip.setPosition(572, 220);
        window_.draw(chip);
    }

    auto color = makeText(assets_.font(), "当前颜色 " + colorName(match_.currentColor()), 18, sf::Color::White);
    centerOrigin(color);
    color.setPosition(590, 210);
    sf::RectangleShape colorPlate({120, 26});
    colorPlate.setOrigin(60, 13);
    colorPlate.setPosition(590, 210);
    colorPlate.setFillColor(sf::Color(0, 0, 0, 120));
    window_.draw(colorPlate);
    window_.draw(color);

    auto dir = makeText(assets_.font(), match_.direction() == 1 ? "方向 顺时针" : "方向 逆时针", 18, sf::Color::White);
    sf::RectangleShape dirPlate({120, 26});
    dirPlate.setPosition(524, 416);
    dirPlate.setFillColor(sf::Color(0, 0, 0, 120));
    window_.draw(dirPlate);
    dir.setPosition(530, 418);
    window_.draw(dir);
}

void App::drawHud() {
    const auto point = mouse();
    drawButton(hudButtons_[0], hudButtons_[0].bounds.contains(point));
    drawButton(hudButtons_[1], hudButtons_[1].bounds.contains(point));
    if (match_.phase() == TurnPhase::UnoCall) {
        drawButton(hudButtons_[2], hudButtons_[2].bounds.contains(point));
        auto timer = makeText(assets_.font(), "剩余 " + std::to_string(std::max(0, static_cast<int>(std::ceil(match_.unoTimer())))) + " 秒",
                              20, sf::Color(255, 230, 120));
        timer.setPosition(860, 62);
        window_.draw(timer);
    }
    if (match_.phase() == TurnPhase::AfterDraw && match_.currentPlayer() == kHumanIndex) {
        drawButton(hudButtons_[3], hudButtons_[3].bounds.contains(point));
    }

    auto status = makeText(assets_.font(), match_.status(), 22, sf::Color::White);
    const auto statusBounds = status.getLocalBounds();
    sf::RectangleShape statusPlate({statusBounds.width + 16.0f, 32.0f});
    statusPlate.setPosition(272, 18);
    statusPlate.setFillColor(sf::Color(0, 0, 0, 130));
    window_.draw(statusPlate);
    status.setPosition(280, 22);
    window_.draw(status);

    if (bannerTimer_ > 0.0f && !banner_.empty()) {
        auto banner = makeText(assets_.font(), banner_, 18, sf::Color(255, 230, 120));
        const auto bounds = banner.getLocalBounds();
        sf::RectangleShape toast({bounds.width + 20.0f, 28.0f});
        toast.setPosition(492, 18);
        toast.setFillColor(sf::Color(20, 40, 28, 220));
        window_.draw(toast);
        banner.setPosition(502, 20);
        window_.draw(banner);
    }
}

void App::drawDialog(const std::string& title, const std::string& body) {
    sf::RectangleShape dim({static_cast<float>(kWidth), static_cast<float>(kHeight)});
    dim.setFillColor(sf::Color(0, 0, 0, 150));
    window_.draw(dim);

    sf::RectangleShape panel({760, 340});
    panel.setPosition(210, 140);
    panel.setFillColor(sf::Color(28, 30, 38));
    panel.setOutlineThickness(2);
    panel.setOutlineColor(sf::Color(255, 255, 255, 60));
    window_.draw(panel);

    auto titleText = makeText(assets_.font(), title, 32, sf::Color::White);
    titleText.setPosition(250, 168);
    window_.draw(titleText);

    auto bodyText = makeText(assets_.font(), body, 20, sf::Color(230, 230, 230));
    bodyText.setPosition(250, 220);
    window_.draw(bodyText);

    auto hint = makeText(assets_.font(), "点击任意处关闭", 18, sf::Color(180, 180, 180));
    hint.setPosition(250, 440);
    window_.draw(hint);
}

void App::drawColorPicker() {
    sf::RectangleShape dim({static_cast<float>(kWidth), static_cast<float>(kHeight)});
    dim.setFillColor(sf::Color(0, 0, 0, 140));
    window_.draw(dim);
    sf::RectangleShape panel({520, 240});
    panel.setPosition(330, 200);
    panel.setFillColor(sf::Color(24, 24, 30));
    window_.draw(panel);
    auto title = makeText(assets_.font(), "选个颜色吧", 30, sf::Color::White);
    centerOrigin(title);
    title.setPosition(590, 250);
    window_.draw(title);
    const auto point = mouse();
    const Color colors[] = {Color::Red, Color::Yellow, Color::Green, Color::Blue};
    for (int i = 0; i < 4; ++i) {
        const auto& button = colorButtons_[i];
        if (const auto* chip = assets_.colorChip(colors[i])) {
            sf::Sprite sprite(*chip);
            const float scale = button.bounds.width / static_cast<float>(chip->getSize().x);
            sprite.setScale(scale, scale);
            sprite.setPosition(button.bounds.left, button.bounds.top);
            if (button.bounds.contains(point)) {
                sprite.setColor(sf::Color(255, 255, 255, 220));
            }
            window_.draw(sprite);
        } else {
            drawButton(button, button.bounds.contains(point));
        }
    }
}

void App::drawResult() {
    sf::RectangleShape dim({static_cast<float>(kWidth), static_cast<float>(kHeight)});
    dim.setFillColor(sf::Color(0, 0, 0, 160));
    window_.draw(dim);
    const bool win = match_.winner() == kHumanIndex;
    auto title = makeText(assets_.font(), win ? "你赢了" : "你输了", 48, sf::Color::White);
    centerOrigin(title);
    title.setPosition(590, 250);
    window_.draw(title);
    auto detail = makeText(assets_.font(), match_.status(), 22, sf::Color(230, 230, 230));
    centerOrigin(detail);
    detail.setPosition(590, 310);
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
        dim.setFillColor(sf::Color(0, 20, 10, 35));
        window_.draw(dim);
    } else {
        window_.clear(sf::Color(18, 92, 52));
        sf::CircleShape table(300);
        table.setScale(1.7f, 1.0f);
        table.setOrigin(300, 300);
        table.setPosition(590, 320);
        table.setFillColor(sf::Color(24, 120, 68));
        table.setOutlineThickness(10);
        table.setOutlineColor(sf::Color(196, 154, 72));
        window_.draw(table);
    }
    drawHands();
    drawCenter();
    drawHud();
    drawAnimation();
    if (overlay_ == Overlay::Color || match_.phase() == TurnPhase::ChooseColor) {
        if (match_.currentPlayer() == kHumanIndex || match_.player(kHumanIndex).hand.size() == 7) {
            drawColorPicker();
        }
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
                       "摸到能出的牌可以立刻打出。\n"
                       "只剩一张牌时必须喊 UNO，否则罚摸两张。");
        } else if (overlay_ == Overlay::About) {
            std::string body = "UNO 重构版\n使用 SFML 与 C++\n本地对战：你对阵三名电脑。\n存档路径：saves/uno-save.txt";
            if (!banner_.empty()) {
                body += "\n" + banner_;
            }
            drawDialog("关于", body);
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
