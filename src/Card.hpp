#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace uno {

enum class Color { Red, Yellow, Green, Blue, Wild };

enum class Rank {
    N0,
    N1,
    N2,
    N3,
    N4,
    N5,
    N6,
    N7,
    N8,
    N9,
    Skip,
    Reverse,
    DrawTwo,
    Wild,
    WildDrawFour
};

struct Card {
    Color color = Color::Wild;
    Rank rank = Rank::Wild;

    bool isWild() const { return rank == Rank::Wild || rank == Rank::WildDrawFour; }
    bool isNumber() const { return rank >= Rank::N0 && rank <= Rank::N9; }
    int number() const { return static_cast<int>(rank); }

    std::string code() const;
    std::string label() const;
};

bool operator==(const Card& a, const Card& b);
bool operator!=(const Card& a, const Card& b);

std::optional<Card> parseCard(std::string_view code);
std::optional<Color> parseColor(std::string_view code);
char colorCode(Color color);
std::string colorName(Color color);
Color paintColor(const Card& card, Color chosenColor);

}  // namespace uno
