#include "Assets.hpp"

#include "Log.hpp"

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace uno {
namespace {

constexpr unsigned kCardW = 140;
constexpr unsigned kCardH = 210;
constexpr float kPi = 3.14159265f;

std::vector<std::string> fontCandidates() {
    return {
        "resources/UnoUI.otf",
        "resources/font.otf",
        "resources/font.ttf",
        "/Library/Fonts/Arial Unicode.ttf",
        "/System/Library/Fonts/Supplemental/Arial Unicode.ttf",
        "/System/Library/Fonts/Hiragino Sans GB.ttc",
        "C:/Windows/Fonts/msyh.ttc",
        "C:/Windows/Fonts/msyh.ttf",
        "C:/Windows/Fonts/simhei.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
        "/usr/share/fonts/truetype/noto/NotoSansCJK-Regular.ttc",
        "/usr/share/fonts/truetype/wqy/wqy-microhei.ttc",
    };
}

void drawCentered(sf::RenderTarget& target, const sf::Font& font, const std::string& text, unsigned size,
                  sf::Color color, sf::Vector2f center) {
    sf::Text label(sf::String::fromUtf8(text.begin(), text.end()), font, size);
    label.setFillColor(color);
    const auto bounds = label.getLocalBounds();
    label.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top + bounds.height / 2.0f);
    label.setPosition(center);
    target.draw(label);
}

}  // namespace

sf::Color toSfColor(Color color) {
    switch (color) {
        case Color::Red:
            return sf::Color(220, 48, 48);
        case Color::Yellow:
            return sf::Color(242, 196, 36);
        case Color::Green:
            return sf::Color(46, 168, 78);
        case Color::Blue:
            return sf::Color(42, 108, 214);
        case Color::Wild:
            return sf::Color(36, 36, 42);
    }
    return sf::Color::Black;
}

bool Assets::loadFont() {
    for (const auto& path : fontCandidates()) {
        if (std::filesystem::exists(path) && font_.loadFromFile(path)) {
            logInfo("字体: " + path);
            return true;
        }
    }
    logError("找不到可用字体，请把中文字体放到 resources/UnoUI.otf");
    return false;
}

sf::SoundBuffer Assets::makeTone(float frequency, float seconds, float volume) const {
    const unsigned sampleRate = 22050;
    const auto count = static_cast<std::size_t>(seconds * sampleRate);
    std::vector<sf::Int16> samples(count);
    for (std::size_t i = 0; i < count; ++i) {
        const float t = static_cast<float>(i) / sampleRate;
        const float env = 1.0f - static_cast<float>(i) / static_cast<float>(count);
        const float wave = std::sin(2.0f * kPi * frequency * t);
        samples[i] = static_cast<sf::Int16>(wave * env * volume * 28000);
    }
    sf::SoundBuffer buffer;
    buffer.loadFromSamples(samples.data(), samples.size(), 1, sampleRate);
    return buffer;
}

sf::Texture Assets::makeCardBack() const {
    sf::RenderTexture rt;
    rt.create(kCardW, kCardH);
    rt.clear(sf::Color::Transparent);

    sf::RectangleShape body({static_cast<float>(kCardW - 8), static_cast<float>(kCardH - 8)});
    body.setPosition(4, 4);
    body.setFillColor(sf::Color(28, 28, 34));
    body.setOutlineThickness(4);
    body.setOutlineColor(sf::Color::White);
    rt.draw(body);

    sf::CircleShape oval(48);
    oval.setScale(1.0f, 1.45f);
    oval.setOrigin(48, 48);
    oval.setPosition(kCardW / 2.0f, kCardH / 2.0f);
    oval.setFillColor(sf::Color(196, 32, 42));
    rt.draw(oval);

    drawCentered(rt, font_, "UNO", 28, sf::Color::White, {kCardW / 2.0f, kCardH / 2.0f});
    rt.display();

    sf::Texture texture = rt.getTexture();
    texture.setSmooth(true);
    return texture;
}

sf::Texture Assets::makeCardTexture(const Card& card, Color paint) const {
    sf::RenderTexture rt;
    rt.create(kCardW, kCardH);
    rt.clear(sf::Color::Transparent);

    const sf::Color fill = card.isWild() ? sf::Color(32, 32, 38) : toSfColor(paint);

    sf::RectangleShape body({static_cast<float>(kCardW - 8), static_cast<float>(kCardH - 8)});
    body.setPosition(4, 4);
    body.setFillColor(fill);
    body.setOutlineThickness(5);
    body.setOutlineColor(sf::Color::White);
    rt.draw(body);

    if (card.isWild()) {
        const sf::Color quarters[] = {toSfColor(Color::Red), toSfColor(Color::Yellow), toSfColor(Color::Green),
                                      toSfColor(Color::Blue)};
        for (int i = 0; i < 4; ++i) {
            sf::RectangleShape q({46, 70});
            q.setFillColor(quarters[i]);
            q.setPosition(24.0f + (i % 2) * 46.0f, 40.0f + (i / 2) * 70.0f);
            rt.draw(q);
        }
    } else {
        sf::CircleShape oval(46);
        oval.setScale(1.0f, 1.35f);
        oval.setOrigin(46, 46);
        oval.setPosition(kCardW / 2.0f, kCardH / 2.0f);
        oval.setFillColor(sf::Color(255, 255, 255, 230));
        rt.draw(oval);
    }

    const sf::Color ink = card.isWild() ? sf::Color::White : toSfColor(paint);
    drawCentered(rt, font_, card.label(), card.isNumber() ? 54 : 32, ink, {kCardW / 2.0f, kCardH / 2.0f});
    drawCentered(rt, font_, card.label(), 18, sf::Color::White, {28, 28});
    rt.display();

    sf::Texture texture = rt.getTexture();
    texture.setSmooth(true);
    return texture;
}

void Assets::loadOptionalImages() {
    const std::pair<const char*, const char*> files[] = {
        {"menu", "resources/background.jpg"},
        {"table", "resources/game.png"},
    };
    for (const auto& file : files) {
        if (!std::filesystem::exists(file.second)) {
            continue;
        }
        sf::Texture texture;
        if (texture.loadFromFile(file.second)) {
            texture.setSmooth(true);
            backgrounds_[file.first] = std::move(texture);
            logInfo(std::string("载入自定义背景 ") + file.second);
        }
    }
}

void Assets::loadMusic() {
    const char* paths[] = {"resources/bgm.ogg", "resources/bgm.wav"};
    for (const char* path : paths) {
        if (std::filesystem::exists(path) && music_.openFromFile(path)) {
            music_.setLoop(true);
            music_.setVolume(35);
            hasMusic_ = true;
            logInfo(std::string("背景音乐: ") + path);
            return;
        }
    }
}

bool Assets::load() {
    if (!loadFont()) {
        return false;
    }
    cardBack_ = makeCardBack();
    drawBuffer_ = makeTone(420, 0.12f, 0.7f);
    skipBuffer_ = makeTone(180, 0.18f, 0.8f);
    reverseBuffer_ = makeTone(520, 0.16f, 0.7f);
    clickBuffer_ = makeTone(660, 0.07f, 0.5f);
    unoBuffer_ = makeTone(740, 0.22f, 0.8f);
    winBuffer_ = makeTone(880, 0.35f, 0.8f);
    drawSound_.setBuffer(drawBuffer_);
    skipSound_.setBuffer(skipBuffer_);
    reverseSound_.setBuffer(reverseBuffer_);
    clickSound_.setBuffer(clickBuffer_);
    unoSound_.setBuffer(unoBuffer_);
    winSound_.setBuffer(winBuffer_);
    loadOptionalImages();
    loadMusic();
    return true;
}

const sf::Texture& Assets::cardTexture(const Card& card, Color chosenColor) const {
    const Color paint = paintColor(card, chosenColor);
    const std::string key = card.code() + colorCode(paint);
    auto it = cardTextures_.find(key);
    if (it == cardTextures_.end()) {
        it = cardTextures_.emplace(key, makeCardTexture(card, paint)).first;
    }
    return it->second;
}

const sf::Texture* Assets::optionalBackground(const std::string& key) const {
    auto it = backgrounds_.find(key);
    if (it == backgrounds_.end()) {
        return nullptr;
    }
    return &it->second;
}

void Assets::playDraw() { drawSound_.play(); }
void Assets::playSkip() { skipSound_.play(); }
void Assets::playReverse() { reverseSound_.play(); }
void Assets::playClick() { clickSound_.play(); }
void Assets::playUno() { unoSound_.play(); }
void Assets::playWin() { winSound_.play(); }

}  // namespace uno
