#include "Rules.hpp"

namespace uno {

bool canPlay(const Card& card, const Card& top, Color currentColor, int pendingDraw, bool drawTwoOnly) {
    if (pendingDraw > 0 && drawTwoOnly) {
        return card.rank == Rank::DrawTwo;
    }
    if (card.isWild()) {
        return pendingDraw == 0;
    }
    if (card.color == currentColor) {
        return true;
    }
    if (!top.isWild() && card.rank == top.rank) {
        return true;
    }
    return false;
}

}  // namespace uno
