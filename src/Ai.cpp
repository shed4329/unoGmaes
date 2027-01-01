#include "Ai.hpp"

#include "Rules.hpp"

#include <array>

namespace uno {
namespace {

int colorCount(const Player& player, Color color) {
    int count = 0;
    for (const Card& card : player.hand) {
        if (!card.isWild() && card.color == color) {
            ++count;
        }
    }
    return count;
}

int scoreCard(const Card& card, const Match& match, int playerIndex) {
    const int next = (playerIndex + match.direction() + kPlayerCount) % kPlayerCount;
    const int nextCount = static_cast<int>(match.player(next).hand.size());
    int score = 0;
    if (card.rank == Rank::DrawTwo || card.rank == Rank::WildDrawFour) {
        score += nextCount <= 2 ? 80 : 40;
    } else if (card.rank == Rank::Skip || card.rank == Rank::Reverse) {
        score += nextCount <= 2 ? 70 : 30;
    } else if (card.isWild()) {
        score += 5;
    } else {
        score += 20 + card.number();
    }
    if (!card.isWild() && card.color == match.currentColor()) {
        score += 8;
    }
    if (match.player(playerIndex).hand.size() == 2) {
        score += 10;
    }
    return score;
}

}  // namespace

Color chooseAiColor(const Match& match, int playerIndex) {
    const Color colors[] = {Color::Red, Color::Yellow, Color::Green, Color::Blue};
    Color best = Color::Red;
    int bestCount = -1;
    for (Color color : colors) {
        const int count = colorCount(match.player(playerIndex), color);
        if (count > bestCount) {
            bestCount = count;
            best = color;
        }
    }
    return best;
}

AiDecision chooseAiAction(const Match& match, int playerIndex) {
    AiDecision decision;
    if (match.phase() == TurnPhase::AfterDraw) {
        const auto legal = match.legalHandIndices(playerIndex);
        if (!legal.empty()) {
            decision.type = AiDecision::Type::Play;
            decision.handIndex = legal.front();
            decision.color = chooseAiColor(match, playerIndex);
            return decision;
        }
        decision.type = AiDecision::Type::Pass;
        return decision;
    }

    const auto legal = match.legalHandIndices(playerIndex);
    if (legal.empty()) {
        decision.type = AiDecision::Type::Draw;
        return decision;
    }

    int bestIndex = legal.front();
    int bestScore = -1;
    for (int index : legal) {
        const int score = scoreCard(match.player(playerIndex).hand[index], match, playerIndex);
        if (score > bestScore) {
            bestScore = score;
            bestIndex = index;
        }
    }
    decision.type = AiDecision::Type::Play;
    decision.handIndex = bestIndex;
    decision.color = chooseAiColor(match, playerIndex);
    return decision;
}

}  // namespace uno
