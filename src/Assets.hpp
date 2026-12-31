#pragma once

#include "Card.hpp"

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>

#include <map>
#include <string>

namespace uno {

class Assets {
public:
    bool load();

    const sf::Font& font() const { return font_; }
    const sf::Texture& cardTexture(const Card& card, Color chosenColor) const;
    const sf::Texture& cardBack() const { return cardBack_; }
    const sf::Texture* optionalBackground(const std::string& key) const;

    void playDraw();
    void playSkip();
    void playReverse();
    void playClick();
    void playUno();
    void playWin();

    sf::Music& music() { return music_; }
    bool hasMusic() const { return hasMusic_; }

private:
    sf::Texture makeCardTexture(const Card& card, Color paint) const;
    sf::Texture makeCardBack() const;
    sf::SoundBuffer makeTone(float frequency, float seconds, float volume) const;
    bool loadFont();
    void loadOptionalImages();
    void loadMusic();

    sf::Font font_;
    sf::Texture cardBack_;
    mutable std::map<std::string, sf::Texture> cardTextures_;
    std::map<std::string, sf::Texture> backgrounds_;

    sf::SoundBuffer drawBuffer_;
    sf::SoundBuffer skipBuffer_;
    sf::SoundBuffer reverseBuffer_;
    sf::SoundBuffer clickBuffer_;
    sf::SoundBuffer unoBuffer_;
    sf::SoundBuffer winBuffer_;
    sf::Sound drawSound_;
    sf::Sound skipSound_;
    sf::Sound reverseSound_;
    sf::Sound clickSound_;
    sf::Sound unoSound_;
    sf::Sound winSound_;
    sf::Music music_;
    bool hasMusic_ = false;
};

sf::Color toSfColor(Color color);

}  // namespace uno
