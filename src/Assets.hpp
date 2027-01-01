#pragma once

#include "Card.hpp"

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>

#include <map>
#include <string>
#include <vector>

namespace uno {

enum class AnimKind { Reverse, Skip, DrawTwo, DrawFour, ColorChange };

class Assets {
public:
    bool load();

    const sf::Font& font() const { return font_; }
    const sf::Texture& cardTexture(const Card& card, Color chosenColor) const;
    const sf::Texture& cardBack() const { return cardBack_; }
    const sf::Texture* optionalBackground(const std::string& key) const;
    const sf::Texture* colorChip(Color color) const;
    const sf::Texture* unoBubble() const;
    const sf::Texture* ui(const std::string& key) const;
    const sf::Texture* animFrame(AnimKind kind, int frame) const;
    int animFrameCount(AnimKind kind) const;
    sf::IntRect animFrameRect(AnimKind kind, int frame) const;

    void playDraw();
    void playSkip();
    void playReverse();
    void playClick();
    void playUno();
    void playWin();
    void playFirework();

    sf::Music& music() { return music_; }
    bool hasMusic() const { return hasMusic_; }
    bool hasDeckArt() const { return hasDeckArt_; }

private:
    sf::Texture makeCardTexture(const Card& card, Color paint) const;
    sf::Texture makeCardBack() const;
    sf::Texture sliceDeck(const Card& card) const;
    sf::SoundBuffer makeTone(float frequency, float seconds, float volume) const;
    bool loadFont();
    bool loadDeckArt();
    void loadOptionalImages();
    void loadUiImages();
    void loadSounds();
    void loadMusic();
    void loadAnimations();
    bool loadBuffer(sf::SoundBuffer& buffer, const std::string& path);

    sf::Font font_;
    sf::Image deckImage_;
    sf::Texture cardBack_;
    mutable std::map<std::string, sf::Texture> cardTextures_;
    std::map<std::string, sf::Texture> backgrounds_;
    std::map<Color, sf::Texture> colorChips_;
    std::map<std::string, sf::Texture> uiTextures_;
    sf::Texture unoBubble_;
    bool hasUnoBubble_ = false;
    bool hasDeckArt_ = false;

    std::vector<sf::Texture> reverseFrames_;
    std::vector<sf::Texture> skipFrames_;
    std::vector<sf::Texture> colorFrames_;
    sf::Texture drawTwoSheet_;
    sf::Texture drawFourSheet_;
    bool hasDrawTwo_ = false;
    bool hasDrawFour_ = false;

    sf::SoundBuffer drawBuffer_;
    sf::SoundBuffer skipBuffer_;
    sf::SoundBuffer reverseBuffer_;
    sf::SoundBuffer clickBuffer_;
    sf::SoundBuffer unoBuffer_;
    sf::SoundBuffer winBuffer_;
    sf::SoundBuffer fireworkBuffer_;
    sf::Sound drawSound_;
    sf::Sound skipSound_;
    sf::Sound reverseSound_;
    sf::Sound clickSound_;
    sf::Sound unoSound_;
    sf::Sound winSound_;
    sf::Sound fireworkSound_;
    sf::Music music_;
    bool hasMusic_ = false;
};

sf::Color toSfColor(Color color);

}  // namespace uno
