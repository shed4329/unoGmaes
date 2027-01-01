#pragma once

#include "Card.hpp"
#include "Match.hpp"

#include <array>
#include <string>
#include <vector>

namespace uno {

struct SaveData {
    int current = 0;
    int direction = 1;
    Color currentColor = Color::Red;
    TurnPhase phase = TurnPhase::Play;
    int pendingDraw = 0;
    bool pendingSkip = false;
    bool pendingDrawTwoStack = false;
    float unoTimer = 0.0f;
    int winner = -1;
    Card top{};
    std::vector<Card> drawPile;
    std::vector<Card> discardPile;
    std::array<std::vector<Card>, kPlayerCount> hands;
};

SaveData captureSave(const Match& match);
bool writeSaveFile(const std::string& path, const SaveData& data, std::string& error);
bool readSaveFile(const std::string& path, SaveData& data, std::string& error);
std::string defaultSavePath();

}  // namespace uno
