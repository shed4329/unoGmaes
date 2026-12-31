#pragma once

#include "Match.hpp"

namespace uno {

struct AiDecision {
    enum class Type { Play, Draw, Pass } type = Type::Draw;
    int handIndex = -1;
    Color color = Color::Red;
};

AiDecision chooseAiAction(const Match& match, int playerIndex);
Color chooseAiColor(const Match& match, int playerIndex);

}  // namespace uno
