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
constexpr int kDeckCardW = 240;
constexpr int kDeckCardH = 360;
constexpr float kPi = 3.14159265f;

std::vector<std::string> fontCandidates() {
    return {
        "resources/OPPOSans.ttf",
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

int colorRow(Color color) {
    switch (color) {
        case Color::Red:
            return 0;
        case Color::Yellow:
            return 1;
        case Color::Green:
            return 2;
        case Color::Blue:
            return 3;
        case Color::Wild:
            return 0;
    }
    return 0;
}

int rankColumn(Rank rank) {
    if (rank == Rank::Wild || rank == Rank::WildDrawFour) {
        return 13;
    }
    return static_cast<int>(rank);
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

bool Assets::loadBuffer(sf::SoundBuffer& buffer, const std::string& path) {
    return std::filesystem::exists(path) && buffer.loadFromFile(path);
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

bool Assets::loadDeckArt() {
    if (!std::filesystem::exists("resources/deck.png") || !deckImage_.loadFromFile("resources/deck.png")) {
        return false;
    }
    hasDeckArt_ = true;
    logInfo("载入原版牌面 resources/deck.png");
    return true;
}

sf::Texture Assets::sliceDeck(const Card& card) const {
    int column = rankColumn(card.rank);
    int row = colorRow(card.color);
    if (card.rank == Rank::Wild) {
        column = 13;
        row = 0;
    } else if (card.rank == Rank::WildDrawFour) {
        column = 13;
        row = 4;
    }

    sf::Image sub;
    sub.create(kDeckCardW, kDeckCardH);
    sub.copy(deckImage_, 0, 0, sf::IntRect(column * kDeckCardW, row * kDeckCardH, kDeckCardW, kDeckCardH));
    sf::Texture texture;
    texture.loadFromImage(sub);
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
            logInfo(std::string("载入背景 ") + file.second);
        }
    }

    const std::pair<Color, const char*> chips[] = {
        {Color::Red, "resources/red.png"},
        {Color::Yellow, "resources/yellow.png"},
        {Color::Green, "resources/green.png"},
        {Color::Blue, "resources/blue.png"},
    };
    for (const auto& chip : chips) {
        sf::Texture texture;
        if (std::filesystem::exists(chip.second) && texture.loadFromFile(chip.second)) {
            texture.setSmooth(true);
            colorChips_[chip.first] = std::move(texture);
        }
    }

    if (std::filesystem::exists("resources/unoCall.png") && unoBubble_.loadFromFile("resources/unoCall.png")) {
        unoBubble_.setSmooth(true);
        hasUnoBubble_ = true;
    }
}

void Assets::loadUiImages() {
    const std::pair<const char*, const char*> files[] = {
        {"start", "resources/startGame.png"},
        {"intro", "resources/intro.png"},
        {"about", "resources/about.png"},
        {"load", "resources/readRecord.png"},
        {"back", "resources/back.png"},
        {"save", "resources/save.png"},
        {"unoButton", "resources/one.png"},
        {"dialog", "resources/dialogBackground.png"},
        {"left", "resources/left.png"},
        {"right", "resources/right.png"},
        {"up", "resources/up.png"},
        {"down", "resources/down.png"},
    };
    for (const auto& file : files) {
        if (!std::filesystem::exists(file.second)) {
            continue;
        }
        sf::Texture texture;
        bool loaded = false;
        if (std::string(file.first) == "dialog") {
            sf::Image image;
            if (image.loadFromFile(file.second)) {
                const auto size = image.getSize();
                for (unsigned y = 0; y < size.y; ++y) {
                    for (unsigned x = 0; x < size.x; ++x) {
                        const bool corner = (x < 48 || x + 48 >= size.x) && (y < 48 || y + 48 >= size.y);
                        if (!corner) {
                            continue;
                        }
                        const sf::Color pixel = image.getPixel(x, y);
                        if (pixel.r > 230 && pixel.g > 230 && pixel.b > 230) {
                            image.setPixel(x, y, sf::Color(pixel.r, pixel.g, pixel.b, 0));
                        }
                    }
                }
                loaded = texture.loadFromImage(image);
            }
        } else {
            loaded = texture.loadFromFile(file.second);
        }
        if (loaded) {
            texture.setSmooth(true);
            uiTextures_[file.first] = std::move(texture);
            logInfo(std::string("载入界面素材 ") + file.second);
        }
    }
}

void Assets::loadSounds() {
    if (!loadBuffer(drawBuffer_, "resources/draw.ogg")) {
        drawBuffer_ = makeTone(420, 0.12f, 0.7f);
    }
    if (!loadBuffer(skipBuffer_, "resources/ban.ogg")) {
        skipBuffer_ = makeTone(180, 0.18f, 0.8f);
    }
    if (!loadBuffer(reverseBuffer_, "resources/reverse.ogg")) {
        reverseBuffer_ = makeTone(520, 0.16f, 0.7f);
    }
    clickBuffer_ = makeTone(660, 0.07f, 0.5f);
    unoBuffer_ = makeTone(740, 0.22f, 0.8f);
    winBuffer_ = makeTone(880, 0.35f, 0.8f);
    {
        const unsigned sampleRate = 22050;
        const float seconds = 0.28f;
        const auto count = static_cast<std::size_t>(seconds * sampleRate);
        std::vector<sf::Int16> samples(count);
        std::uint32_t noise = 0xA341316Cu;
        for (std::size_t i = 0; i < count; ++i) {
            noise = noise * 1664525u + 1013904223u;
            const float t = static_cast<float>(i) / sampleRate;
            const float env = std::exp(-t * 14.0f);
            const float crackle = (static_cast<int>(noise >> 16) / 32768.0f) - 1.0f;
            const float boom = std::sin(2.0f * kPi * 90.0f * t) * std::exp(-t * 10.0f);
            samples[i] = static_cast<sf::Int16>((crackle * 0.55f + boom * 0.7f) * env * 22000);
        }
        fireworkBuffer_.loadFromSamples(samples.data(), samples.size(), 1, sampleRate);
    }
    drawSound_.setBuffer(drawBuffer_);
    skipSound_.setBuffer(skipBuffer_);
    reverseSound_.setBuffer(reverseBuffer_);
    clickSound_.setBuffer(clickBuffer_);
    unoSound_.setBuffer(unoBuffer_);
    winSound_.setBuffer(winBuffer_);
    fireworkSound_.setBuffer(fireworkBuffer_);
    fireworkSound_.setVolume(55);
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

void Assets::loadAnimations() {
    for (int i = 2; i <= 50; ++i) {
        const std::string path = "resources/animation/rotation/" + std::to_string(i) + ".png";
        sf::Texture texture;
        if (std::filesystem::exists(path) && texture.loadFromFile(path)) {
            reverseFrames_.push_back(std::move(texture));
        }
    }
    for (int i = 1; i <= 2; ++i) {
        const std::string path = "resources/animation/ban/" + std::to_string(i) + ".png";
        sf::Texture texture;
        if (std::filesystem::exists(path) && texture.loadFromFile(path)) {
            skipFrames_.push_back(std::move(texture));
        }
    }
    for (int i = 1; i <= 11; ++i) {
        const std::string path = "resources/animation/colorChange/" + std::to_string(i) + ".png";
        sf::Texture texture;
        if (std::filesystem::exists(path) && texture.loadFromFile(path)) {
            colorFrames_.push_back(std::move(texture));
        }
    }
    if (std::filesystem::exists("resources/animation/draw2.png") &&
        drawTwoSheet_.loadFromFile("resources/animation/draw2.png")) {
        hasDrawTwo_ = true;
    }
    if (std::filesystem::exists("resources/animation/draw4.png") &&
        drawFourSheet_.loadFromFile("resources/animation/draw4.png")) {
        hasDrawFour_ = true;
    }
}

bool Assets::load() {
    if (!loadFont()) {
        return false;
    }
    loadDeckArt();
    if (std::filesystem::exists("resources/uno.png") && cardBack_.loadFromFile("resources/uno.png")) {
        cardBack_.setSmooth(true);
        logInfo("载入原版牌背 resources/uno.png");
    } else {
        cardBack_ = makeCardBack();
    }
    loadSounds();
    loadOptionalImages();
    loadUiImages();
    loadAnimations();
    loadMusic();
    return true;
}

const sf::Texture& Assets::cardTexture(const Card& card, Color chosenColor) const {
    const Color paint = paintColor(card, chosenColor);
    const std::string key = hasDeckArt_ ? card.code() : card.code() + colorCode(paint);
    auto it = cardTextures_.find(key);
    if (it == cardTextures_.end()) {
        sf::Texture texture = hasDeckArt_ ? sliceDeck(card) : makeCardTexture(card, paint);
        it = cardTextures_.emplace(key, std::move(texture)).first;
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

const sf::Texture* Assets::colorChip(Color color) const {
    auto it = colorChips_.find(color);
    if (it == colorChips_.end()) {
        return nullptr;
    }
    return &it->second;
}

const sf::Texture* Assets::unoBubble() const {
    return hasUnoBubble_ ? &unoBubble_ : nullptr;
}

const sf::Texture* Assets::ui(const std::string& key) const {
    auto it = uiTextures_.find(key);
    if (it == uiTextures_.end()) {
        return nullptr;
    }
    return &it->second;
}

int Assets::animFrameCount(AnimKind kind) const {
    switch (kind) {
        case AnimKind::Reverse:
            return static_cast<int>(reverseFrames_.size());
        case AnimKind::Skip:
            return skipFrames_.empty() ? 0 : 10;
        case AnimKind::DrawTwo:
            return hasDrawTwo_ ? 14 : 0;
        case AnimKind::DrawFour:
            return hasDrawFour_ ? 14 : 0;
        case AnimKind::ColorChange:
            return colorFrames_.empty() ? 0 : 22;
    }
    return 0;
}

const sf::Texture* Assets::animFrame(AnimKind kind, int frame) const {
    switch (kind) {
        case AnimKind::Reverse:
            if (frame >= 0 && frame < static_cast<int>(reverseFrames_.size())) {
                return &reverseFrames_[frame];
            }
            break;
        case AnimKind::Skip:
            if (!skipFrames_.empty()) {
                return &skipFrames_[frame % static_cast<int>(skipFrames_.size())];
            }
            break;
        case AnimKind::DrawTwo:
            return hasDrawTwo_ ? &drawTwoSheet_ : nullptr;
        case AnimKind::DrawFour:
            return hasDrawFour_ ? &drawFourSheet_ : nullptr;
        case AnimKind::ColorChange:
            if (!colorFrames_.empty()) {
                const int count = static_cast<int>(colorFrames_.size());
                const int index = frame < count ? frame : (count * 2 - 2 - frame);
                if (index >= 0 && index < count) {
                    return &colorFrames_[index];
                }
            }
            break;
    }
    return nullptr;
}

sf::IntRect Assets::animFrameRect(AnimKind kind, int frame) const {
    if (kind == AnimKind::DrawTwo || kind == AnimKind::DrawFour) {
        const int col = frame % 7;
        const int row = frame / 7;
        return {col * 292, row * 322, 292, 322};
    }
    const sf::Texture* texture = animFrame(kind, frame);
    if (!texture) {
        return {};
    }
    return {0, 0, static_cast<int>(texture->getSize().x), static_cast<int>(texture->getSize().y)};
}

void Assets::playDraw() { drawSound_.play(); }
void Assets::playSkip() { skipSound_.play(); }
void Assets::playReverse() { reverseSound_.play(); }
void Assets::playClick() { clickSound_.play(); }
void Assets::playUno() { unoSound_.play(); }
void Assets::playWin() { winSound_.play(); }
void Assets::playFirework() { fireworkSound_.play(); }

}  // namespace uno
