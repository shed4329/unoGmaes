#include "Deck.hpp"

#include <algorithm>
#include <stdexcept>

namespace uno {

std::vector<Card> Deck::standardDeck() {
    std::vector<Card> cards;
    cards.reserve(108);
    const Color colors[] = {Color::Red, Color::Yellow, Color::Green, Color::Blue};
    for (Color color : colors) {
        cards.push_back(Card{color, Rank::N0});
        for (int copy = 0; copy < 2; ++copy) {
            for (int n = 1; n <= 9; ++n) {
                cards.push_back(Card{color, static_cast<Rank>(n)});
            }
            cards.push_back(Card{color, Rank::Skip});
            cards.push_back(Card{color, Rank::Reverse});
            cards.push_back(Card{color, Rank::DrawTwo});
        }
    }
    for (int i = 0; i < 4; ++i) {
        cards.push_back(Card{Color::Wild, Rank::Wild});
        cards.push_back(Card{Color::Wild, Rank::WildDrawFour});
    }
    return cards;
}

void Deck::reset(std::uint32_t seed) {
    rng_.seed(seed);
    drawPile_ = standardDeck();
    discardPile_.clear();
    std::shuffle(drawPile_.begin(), drawPile_.end(), rng_);
}

void Deck::setCards(std::vector<Card> drawPile, std::vector<Card> discardPile) {
    drawPile_ = std::move(drawPile);
    discardPile_ = std::move(discardPile);
}

void Deck::reshuffleDiscard() {
    if (discardPile_.size() <= 1) {
        return;
    }
    Card top = discardPile_.back();
    discardPile_.pop_back();
    drawPile_ = std::move(discardPile_);
    discardPile_.clear();
    discardPile_.push_back(top);
    std::shuffle(drawPile_.begin(), drawPile_.end(), rng_);
}

Card Deck::draw() {
    if (drawPile_.empty()) {
        reshuffleDiscard();
    }
    if (drawPile_.empty()) {
        throw std::runtime_error("牌堆已空，无法摸牌");
    }
    Card card = drawPile_.back();
    drawPile_.pop_back();
    return card;
}

void Deck::discard(const Card& card) {
    discardPile_.push_back(card);
}

Card Deck::takeTopDiscard() {
    if (discardPile_.empty()) {
        throw std::runtime_error("弃牌堆是空的");
    }
    Card card = discardPile_.back();
    discardPile_.pop_back();
    return card;
}

}  // namespace uno
