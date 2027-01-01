#include "Card.hpp"

namespace uno {
namespace {

char rankCode(Rank rank) {
    switch (rank) {
        case Rank::Skip:
            return 's';
        case Rank::Reverse:
            return 'v';
        case Rank::DrawTwo:
            return 'd';
        case Rank::Wild:
            return 'w';
        case Rank::WildDrawFour:
            return 'f';
        default:
            return static_cast<char>('0' + static_cast<int>(rank));
    }
}

}  // namespace

std::string Card::code() const {
    if (isWild()) {
        return std::string("w") + rankCode(rank);
    }
    return std::string(1, colorCode(color)) + rankCode(rank);
}

std::string Card::label() const {
    switch (rank) {
        case Rank::Skip:
            return "Skip";
        case Rank::Reverse:
            return "Rev";
        case Rank::DrawTwo:
            return "+2";
        case Rank::Wild:
            return "Wild";
        case Rank::WildDrawFour:
            return "+4";
        default:
            return std::to_string(number());
    }
}

bool operator==(const Card& a, const Card& b) {
    return a.color == b.color && a.rank == b.rank;
}

bool operator!=(const Card& a, const Card& b) {
    return !(a == b);
}

std::optional<Color> parseColor(std::string_view code) {
    if (code.empty()) {
        return std::nullopt;
    }
    switch (code[0]) {
        case 'r':
        case 'R':
            return Color::Red;
        case 'y':
        case 'Y':
            return Color::Yellow;
        case 'g':
        case 'G':
            return Color::Green;
        case 'b':
        case 'B':
            return Color::Blue;
        default:
            return std::nullopt;
    }
}

char colorCode(Color color) {
    switch (color) {
        case Color::Red:
            return 'r';
        case Color::Yellow:
            return 'y';
        case Color::Green:
            return 'g';
        case Color::Blue:
            return 'b';
        case Color::Wild:
            return 'w';
    }
    return 'w';
}

std::string colorName(Color color) {
    switch (color) {
        case Color::Red:
            return "红";
        case Color::Yellow:
            return "黄";
        case Color::Green:
            return "绿";
        case Color::Blue:
            return "蓝";
        case Color::Wild:
            return "万能";
    }
    return "";
}

Color paintColor(const Card& card, Color chosenColor) {
    if (card.isWild()) {
        return chosenColor == Color::Wild ? Color::Red : chosenColor;
    }
    return card.color;
}

std::optional<Card> parseCard(std::string_view code) {
    if (code.size() < 2) {
        return std::nullopt;
    }

    Card card;
    const char colorCh = code[0];
    const std::string_view rest = code.substr(1);

    if (colorCh == 'w' || colorCh == 'W') {
        card.color = Color::Wild;
        if (rest == "w" || rest == "13") {
            card.rank = Rank::Wild;
            return card;
        }
        if (rest == "f" || rest == "14") {
            card.rank = Rank::WildDrawFour;
            return card;
        }
        return std::nullopt;
    }

    auto color = parseColor(code.substr(0, 1));
    if (!color) {
        return std::nullopt;
    }
    card.color = *color;

    if (rest.size() == 1 && rest[0] >= '0' && rest[0] <= '9') {
        card.rank = static_cast<Rank>(rest[0] - '0');
        return card;
    }

    // Original save codes: 10 skip, 11 reverse, 12 +2, 13 wild, 14 +4.
    if (rest == "s" || rest == "10") {
        card.rank = Rank::Skip;
        return card;
    }
    if (rest == "v" || rest == "11") {
        card.rank = Rank::Reverse;
        return card;
    }
    if (rest == "d" || rest == "12") {
        card.rank = Rank::DrawTwo;
        return card;
    }
    if (rest == "13") {
        card.color = Color::Wild;
        card.rank = Rank::Wild;
        return card;
    }
    if (rest == "14") {
        card.color = Color::Wild;
        card.rank = Rank::WildDrawFour;
        return card;
    }
    return std::nullopt;
}

}  // namespace uno
