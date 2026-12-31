#pragma once

#include "Card.hpp"

namespace uno {

// A card is legal when it matches the active color, the top rank, or is wild.
// During a Draw Two stack only another Draw Two may be played.
bool canPlay(const Card& card, const Card& top, Color currentColor, int pendingDraw, bool drawTwoOnly);

}  // namespace uno
