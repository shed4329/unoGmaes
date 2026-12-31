#pragma once

#include "Card.hpp"
#include "Deck.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace uno {

constexpr int kPlayerCount = 4;
constexpr int kHumanIndex = 0;
constexpr float kUnoWindowSeconds = 3.0f;

enum class TurnPhase {
    Play,
    AfterDraw,
    ChooseColor,
    UnoCall,
    Finished
};

struct Player {
    std::string name;
    bool human = false;
    std::vector<Card> hand;
    bool calledUno = false;
};

struct PlayResult {
    bool ok = false;
    std::string message;
};

class Match {
public:
    void start(std::uint32_t seed);
    bool loadFrom(const class SaveData& data, std::string& error);

    const Player& player(int index) const { return players_[index]; }
    Player& player(int index) { return players_[index]; }
    const Deck& deck() const { return deck_; }
    const Card& topCard() const { return deck_.top(); }
    Color currentColor() const { return currentColor_; }
    int currentPlayer() const { return current_; }
    int direction() const { return direction_; }
    int pendingDraw() const { return pendingDraw_; }
    bool pendingSkip() const { return pendingSkip_; }
    bool pendingDrawTwoStack() const { return pendingDrawTwoStack_; }
    TurnPhase phase() const { return phase_; }
    int winner() const { return winner_; }
    float unoTimer() const { return unoTimer_; }
    std::uint32_t seed() const { return seed_; }
    const std::string& status() const { return status_; }
    std::optional<Card> drawnCard() const { return drawnCard_; }

    bool isHumanTurn() const;
    bool canHumanPlay(int handIndex) const;
    bool humanHasPlayableCard() const;
    std::vector<int> legalHandIndices(int playerIndex) const;

    PlayResult playCard(int playerIndex, int handIndex);
    PlayResult drawCard(int playerIndex);
    PlayResult passAfterDraw(int playerIndex);
    PlayResult chooseColor(Color color);
    PlayResult callUno();
    void update(float dt);

    // Used by AI after the match decides the chosen color for wild cards.
    PlayResult playCardWithColor(int playerIndex, int handIndex, Color chosenColor);

private:
    void deal();
    void flipStarter();
    void beginTurn();
    void advanceTurn();
    int nextIndex(int from) const;
    void applyCardEffect(const Card& card);
    void finishIfWon(int playerIndex);
    void requireUnoIfNeeded(int playerIndex);
    void drawMany(int playerIndex, int count);
    bool handHasDrawTwo(int playerIndex) const;
    void setStatus(std::string text);

    std::array<Player, kPlayerCount> players_{};
    Deck deck_;
    Color currentColor_ = Color::Red;
    int current_ = 0;
    int direction_ = 1;
    int pendingDraw_ = 0;
    bool pendingSkip_ = false;
    bool pendingDrawTwoStack_ = false;
    TurnPhase phase_ = TurnPhase::Play;
    TurnPhase phaseAfterColor_ = TurnPhase::Play;
    int winner_ = -1;
    float unoTimer_ = 0.0f;
    std::uint32_t seed_ = 1;
    std::string status_;
    std::optional<Card> drawnCard_;
    Card pendingWild_{};
    int pendingWildPlayer_ = -1;
};

}  // namespace uno
