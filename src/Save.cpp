#include "Save.hpp"

#include "Log.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>

namespace uno {
namespace {

std::string phaseName(TurnPhase phase) {
    switch (phase) {
        case TurnPhase::Play:
            return "Play";
        case TurnPhase::AfterDraw:
            return "AfterDraw";
        case TurnPhase::ChooseColor:
            return "ChooseColor";
        case TurnPhase::UnoCall:
            return "UnoCall";
        case TurnPhase::Finished:
            return "Finished";
    }
    return "Play";
}

TurnPhase parsePhase(const std::string& name) {
    if (name == "AfterDraw") {
        return TurnPhase::AfterDraw;
    }
    if (name == "ChooseColor") {
        return TurnPhase::ChooseColor;
    }
    if (name == "UnoCall") {
        return TurnPhase::UnoCall;
    }
    if (name == "Finished") {
        return TurnPhase::Finished;
    }
    return TurnPhase::Play;
}

void writeCards(std::ostream& out, const std::vector<Card>& cards) {
    for (size_t i = 0; i < cards.size(); ++i) {
        if (i) {
            out << ' ';
        }
        out << cards[i].code();
    }
    out << '\n';
}

bool readCards(const std::string& line, std::vector<Card>& cards, std::string& error) {
    cards.clear();
    std::istringstream in(line);
    std::string token;
    while (in >> token) {
        auto card = parseCard(token);
        if (!card) {
            // Accept original codes such as r10 / r13.
            error = "无法解析卡牌: " + token;
            return false;
        }
        cards.push_back(*card);
    }
    return true;
}

}  // namespace

SaveData captureSave(const Match& match) {
    SaveData data;
    data.current = match.currentPlayer();
    data.direction = match.direction();
    data.currentColor = match.currentColor();
    data.phase = match.phase();
    data.pendingDraw = match.pendingDraw();
    data.pendingSkip = match.pendingSkip();
    data.pendingDrawTwoStack = match.pendingDrawTwoStack();
    data.unoTimer = match.unoTimer();
    data.winner = match.winner();
    data.top = match.topCard();
    data.drawPile = match.deck().drawPile();
    data.discardPile = match.deck().discardPile();
    for (int i = 0; i < kPlayerCount; ++i) {
        data.hands[i] = match.player(i).hand;
    }
    return data;
}

std::string defaultSavePath() {
    std::filesystem::create_directories("saves");
    return "saves/uno-save.txt";
}

bool writeSaveFile(const std::string& path, const SaveData& data, std::string& error) {
    const auto parent = std::filesystem::path(path).parent_path();
    if (!parent.empty()) {
        std::filesystem::create_directories(parent);
    }
    std::ofstream out(path);
    if (!out) {
        error = "无法写入存档: " + path;
        return false;
    }
    out << "UNO2\n";
    out << "current " << data.current << '\n';
    out << "direction " << data.direction << '\n';
    out << "color " << colorCode(data.currentColor) << '\n';
    out << "phase " << phaseName(data.phase) << '\n';
    out << "pendingDraw " << data.pendingDraw << '\n';
    out << "pendingSkip " << (data.pendingSkip ? 1 : 0) << '\n';
    out << "pendingDrawTwoStack " << (data.pendingDrawTwoStack ? 1 : 0) << '\n';
    out << "unoTimer " << data.unoTimer << '\n';
    out << "winner " << data.winner << '\n';
    out << "draw ";
    writeCards(out, data.drawPile);
    out << "discard ";
    writeCards(out, data.discardPile);
    for (int i = 0; i < kPlayerCount; ++i) {
        out << "hand" << i << ' ';
        writeCards(out, data.hands[i]);
    }
    logInfo("存档已写入 " + path);
    return true;
}

bool readSaveFile(const std::string& path, SaveData& data, std::string& error) {
    std::ifstream in(path);
    if (!in) {
        error = "找不到存档: " + path;
        return false;
    }
    std::string header;
    std::getline(in, header);
    if (header != "UNO2") {
        error = "存档格式不受支持";
        return false;
    }

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) {
            continue;
        }
        std::istringstream row(line);
        std::string key;
        row >> key;
        if (key == "current") {
            row >> data.current;
        } else if (key == "direction") {
            row >> data.direction;
        } else if (key == "color") {
            std::string code;
            row >> code;
            auto color = parseColor(code);
            if (!color) {
                error = "存档颜色无效";
                return false;
            }
            data.currentColor = *color;
        } else if (key == "phase") {
            std::string name;
            row >> name;
            data.phase = parsePhase(name);
        } else if (key == "pendingDraw") {
            row >> data.pendingDraw;
        } else if (key == "pendingSkip") {
            int value = 0;
            row >> value;
            data.pendingSkip = value != 0;
        } else if (key == "pendingDrawTwoStack") {
            int value = 0;
            row >> value;
            data.pendingDrawTwoStack = value != 0;
        } else if (key == "unoTimer") {
            row >> data.unoTimer;
        } else if (key == "winner") {
            row >> data.winner;
        } else if (key == "draw") {
            std::string rest;
            std::getline(row, rest);
            if (!readCards(rest, data.drawPile, error)) {
                return false;
            }
        } else if (key == "discard") {
            std::string rest;
            std::getline(row, rest);
            if (!readCards(rest, data.discardPile, error)) {
                return false;
            }
            if (!data.discardPile.empty()) {
                data.top = data.discardPile.back();
            }
        } else if (key.rfind("hand", 0) == 0 && key.size() == 5) {
            const int index = key[4] - '0';
            if (index < 0 || index >= kPlayerCount) {
                error = "存档手牌编号无效";
                return false;
            }
            std::string rest;
            std::getline(row, rest);
            if (!readCards(rest, data.hands[index], error)) {
                return false;
            }
        }
    }
    if (data.discardPile.empty()) {
        error = "存档缺少弃牌堆";
        return false;
    }
    return true;
}

}  // namespace uno
