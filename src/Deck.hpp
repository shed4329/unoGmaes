#pragma once

#include "Card.hpp"

#include <cstdint>
#include <random>
#include <vector>

namespace uno {

class Deck {
public:
    void reset(std::uint32_t seed);
    void setCards(std::vector<Card> drawPile, std::vector<Card> discardPile);

    Card draw();
    void discard(const Card& card);
    Card takeTopDiscard();

    bool empty() const { return drawPile_.empty(); }
    int drawCount() const { return static_cast<int>(drawPile_.size()); }
    const Card& top() const { return discardPile_.back(); }
    const std::vector<Card>& drawPile() const { return drawPile_; }
    const std::vector<Card>& discardPile() const { return discardPile_; }

    static std::vector<Card> standardDeck();

private:
    void reshuffleDiscard();

    std::vector<Card> drawPile_;
    std::vector<Card> discardPile_;
    std::mt19937 rng_{std::random_device{}()};
};

}  // namespace uno
