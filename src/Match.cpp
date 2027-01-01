#include "Match.hpp"

#include "Rules.hpp"
#include "Save.hpp"

#include <sstream>
#include <vector>

namespace uno {
namespace {

const char* kAiNames[] = {"左家", "对家", "右家"};

}  // namespace

void Match::start(std::uint32_t seed) {
    seed_ = seed;
    deck_.reset(seed);
    players_[0] = Player{"你", true, {}, false};
    for (int i = 1; i < kPlayerCount; ++i) {
        players_[i] = Player{kAiNames[i - 1], false, {}, false};
    }
    current_ = kHumanIndex;
    direction_ = 1;
    pendingDraw_ = 0;
    pendingSkip_ = false;
    pendingDrawTwoStack_ = false;
    phase_ = TurnPhase::Play;
    winner_ = -1;
    unoTimer_ = 0.0f;
    drawnCard_.reset();
    pendingWildPlayer_ = -1;
    deal();
    flipStarter();
    beginTurn();
}

void Match::deal() {
    for (int n = 0; n < 7; ++n) {
        for (int p = 0; p < kPlayerCount; ++p) {
            players_[p].hand.push_back(deck_.draw());
        }
    }
}

void Match::flipStarter() {
    std::vector<Card> rejected;
    Card starter = deck_.draw();
    int guard = 0;
    while (starter.rank == Rank::WildDrawFour && guard < 16) {
        rejected.push_back(starter);
        starter = deck_.draw();
        ++guard;
    }
    if (starter.rank == Rank::WildDrawFour) {
        rejected.push_back(starter);
        starter = Card{Color::Red, Rank::N0};
    }
    if (!rejected.empty()) {
        auto drawPile = deck_.drawPile();
        drawPile.insert(drawPile.end(), rejected.begin(), rejected.end());
        deck_.setCards(std::move(drawPile), deck_.discardPile());
    }
    deck_.discard(starter);
    if (starter.isWild()) {
        currentColor_ = Color::Red;
        pendingWild_ = starter;
        pendingWildPlayer_ = kHumanIndex;
        phase_ = TurnPhase::ChooseColor;
        phaseAfterColor_ = TurnPhase::Play;
        setStatus("开局翻到万能牌，请选择颜色");
        return;
    }
    currentColor_ = starter.color;
    setStatus("对局开始，轮到你出牌");
}

void Match::beginTurn() {
    if (phase_ == TurnPhase::Finished || phase_ == TurnPhase::ChooseColor) {
        return;
    }
    drawnCard_.reset();
    players_[current_].calledUno = players_[current_].hand.size() != 1;

    if (pendingSkip_) {
        pendingSkip_ = false;
        setStatus(players_[current_].name + " 被跳过");
        advanceTurn();
        return;
    }

    if (pendingDraw_ > 0) {
        if (pendingDrawTwoStack_ && handHasDrawTwo(current_)) {
            phase_ = TurnPhase::Play;
            setStatus(players_[current_].name + " 可以叠加 +2，或选择承受罚牌");
            return;
        }
        const int count = pendingDraw_;
        pendingDraw_ = 0;
        pendingDrawTwoStack_ = false;
        drawMany(current_, count);
        setStatus(players_[current_].name + " 罚摸 " + std::to_string(count) + " 张");
        advanceTurn();
        return;
    }

    phase_ = TurnPhase::Play;
    if (players_[current_].human) {
        setStatus("轮到你出牌");
    } else {
        setStatus(players_[current_].name + " 正在思考");
    }
}

void Match::advanceTurn() {
    if (phase_ == TurnPhase::Finished) {
        return;
    }
    current_ = nextIndex(current_);
    beginTurn();
}

int Match::nextIndex(int from) const {
    int next = from + direction_;
    if (next < 0) {
        next += kPlayerCount;
    }
    return next % kPlayerCount;
}

bool Match::isHumanTurn() const {
    return current_ == kHumanIndex && players_[kHumanIndex].human &&
           (phase_ == TurnPhase::Play || phase_ == TurnPhase::AfterDraw || phase_ == TurnPhase::UnoCall ||
            phase_ == TurnPhase::ChooseColor);
}

std::vector<int> Match::legalHandIndices(int playerIndex) const {
    std::vector<int> indices;
    const auto& hand = players_[playerIndex].hand;
    for (int i = 0; i < static_cast<int>(hand.size()); ++i) {
        if (phase_ == TurnPhase::AfterDraw) {
            if (!drawnCard_ || hand[i] != *drawnCard_) {
                continue;
            }
        }
        if (canPlay(hand[i], topCard(), currentColor_, pendingDraw_, pendingDrawTwoStack_)) {
            indices.push_back(i);
        }
    }
    return indices;
}

bool Match::canHumanPlay(int handIndex) const {
    if (current_ != kHumanIndex) {
        return false;
    }
    if (phase_ != TurnPhase::Play && phase_ != TurnPhase::AfterDraw) {
        return false;
    }
    if (handIndex < 0 || handIndex >= static_cast<int>(players_[kHumanIndex].hand.size())) {
        return false;
    }
    const auto legal = legalHandIndices(kHumanIndex);
    for (int index : legal) {
        if (index == handIndex) {
            return true;
        }
    }
    return false;
}

bool Match::humanHasPlayableCard() const {
    return !legalHandIndices(kHumanIndex).empty();
}

PlayResult Match::playCard(int playerIndex, int handIndex) {
    return playCardWithColor(playerIndex, handIndex, Color::Wild);
}

PlayResult Match::playCardWithColor(int playerIndex, int handIndex, Color chosenColor) {
    if (phase_ == TurnPhase::Finished) {
        return {false, "对局已经结束"};
    }
    if (playerIndex != current_) {
        return {false, "还没轮到该玩家"};
    }
    if (phase_ != TurnPhase::Play && phase_ != TurnPhase::AfterDraw) {
        return {false, "现在不能出牌"};
    }
    auto& hand = players_[playerIndex].hand;
    if (handIndex < 0 || handIndex >= static_cast<int>(hand.size())) {
        return {false, "手牌索引无效"};
    }

    const Card card = hand[handIndex];
    if (phase_ == TurnPhase::AfterDraw && (!drawnCard_ || card != *drawnCard_)) {
        return {false, "摸牌后只能打出刚摸到的牌"};
    }
    if (!canPlay(card, topCard(), currentColor_, pendingDraw_, pendingDrawTwoStack_)) {
        return {false, "这张牌现在不能出"};
    }

    hand.erase(hand.begin() + handIndex);
    deck_.discard(card);
    drawnCard_.reset();

    if (card.isWild()) {
        pendingWild_ = card;
        pendingWildPlayer_ = playerIndex;
        phase_ = TurnPhase::ChooseColor;
        phaseAfterColor_ = TurnPhase::Play;
        if (chosenColor != Color::Wild) {
            return chooseColor(chosenColor);
        }
        setStatus(players_[playerIndex].name + " 打出万能牌，请选择颜色");
        return {true, status_};
    }

    currentColor_ = card.color;
    applyCardEffect(card);
    finishIfWon(playerIndex);
    if (phase_ == TurnPhase::Finished) {
        return {true, status_};
    }
    requireUnoIfNeeded(playerIndex);
    if (phase_ == TurnPhase::UnoCall) {
        return {true, status_};
    }
    advanceTurn();
    return {true, status_};
}

void Match::applyCardEffect(const Card& card) {
    pendingSkip_ = false;
    if (card.rank == Rank::Skip) {
        pendingSkip_ = true;
    } else if (card.rank == Rank::Reverse) {
        direction_ = -direction_;
    } else if (card.rank == Rank::DrawTwo) {
        pendingDraw_ += 2;
        pendingDrawTwoStack_ = true;
    } else if (card.rank == Rank::WildDrawFour) {
        pendingDraw_ = 4;
        pendingDrawTwoStack_ = false;
        pendingSkip_ = false;
    } else if (card.rank != Rank::Wild) {
        pendingDrawTwoStack_ = false;
    }
}

void Match::finishIfWon(int playerIndex) {
    if (!players_[playerIndex].hand.empty()) {
        return;
    }
    winner_ = playerIndex;
    phase_ = TurnPhase::Finished;
    if (players_[playerIndex].human) {
        setStatus("你出完了所有手牌，获胜！");
    } else {
        setStatus(players_[playerIndex].name + " 出完了手牌，你输了");
    }
}

void Match::requireUnoIfNeeded(int playerIndex) {
    if (players_[playerIndex].hand.size() != 1) {
        players_[playerIndex].calledUno = false;
        return;
    }
    if (players_[playerIndex].human) {
        players_[playerIndex].calledUno = false;
        phase_ = TurnPhase::UnoCall;
        unoTimer_ = kUnoWindowSeconds;
        setStatus("只剩一张牌了，快叫 UNO！");
        return;
    }
    players_[playerIndex].calledUno = true;
    setStatus(players_[playerIndex].name + " 喊了 UNO");
}

PlayResult Match::chooseColor(Color color) {
    if (phase_ != TurnPhase::ChooseColor) {
        return {false, "现在不用选颜色"};
    }
    if (color == Color::Wild) {
        return {false, "请选择红黄绿蓝之一"};
    }
    currentColor_ = color;
    const int playerIndex = pendingWildPlayer_ < 0 ? current_ : pendingWildPlayer_;
    const bool openingWild = deck_.discardPile().size() == 1 && pendingWild_.isWild() &&
                             players_[0].hand.size() + players_[1].hand.size() + players_[2].hand.size() +
                                     players_[3].hand.size() ==
                                 28;
    applyCardEffect(pendingWild_);
    pendingWildPlayer_ = -1;

    if (openingWild) {
        phase_ = TurnPhase::Play;
        phaseAfterColor_ = TurnPhase::Play;
        setStatus("颜色定为" + colorName(color) + "，轮到你出牌");
        return {true, status_};
    }

    finishIfWon(playerIndex);
    if (phase_ == TurnPhase::Finished) {
        return {true, status_};
    }
    requireUnoIfNeeded(playerIndex);
    if (phase_ == TurnPhase::UnoCall) {
        return {true, status_};
    }
    phase_ = TurnPhase::Play;
    advanceTurn();
    return {true, status_};
}

PlayResult Match::drawCard(int playerIndex) {
    if (playerIndex != current_) {
        return {false, "还没轮到该玩家"};
    }
    if (phase_ != TurnPhase::Play) {
        return {false, "现在不能摸牌"};
    }
    if (pendingDraw_ > 0) {
        const int count = pendingDraw_;
        pendingDraw_ = 0;
        pendingDrawTwoStack_ = false;
        drawMany(playerIndex, count);
        setStatus(players_[playerIndex].name + " 承受罚牌，摸了 " + std::to_string(count) + " 张");
        advanceTurn();
        return {true, status_};
    }
    if (!legalHandIndices(playerIndex).empty()) {
        return {false, "还有能出的牌，不能摸牌"};
    }
    Card card = deck_.draw();
    players_[playerIndex].hand.push_back(card);
    drawnCard_ = card;
    if (canPlay(card, topCard(), currentColor_, pendingDraw_, pendingDrawTwoStack_)) {
        phase_ = TurnPhase::AfterDraw;
        setStatus(players_[playerIndex].name + " 摸到可出的牌，可以打出或跳过");
        return {true, status_};
    }
    setStatus(players_[playerIndex].name + " 摸了一张牌");
    advanceTurn();
    return {true, status_};
}

PlayResult Match::passAfterDraw(int playerIndex) {
    if (playerIndex != current_ || phase_ != TurnPhase::AfterDraw) {
        return {false, "现在不能跳过"};
    }
    drawnCard_.reset();
    setStatus(players_[playerIndex].name + " 放弃打出刚摸到的牌");
    advanceTurn();
    return {true, status_};
}

PlayResult Match::callUno() {
    if (phase_ != TurnPhase::UnoCall) {
        return {false, "现在不用叫 UNO"};
    }
    players_[kHumanIndex].calledUno = true;
    unoTimer_ = 0.0f;
    setStatus("UNO！");
    phase_ = TurnPhase::Play;
    advanceTurn();
    return {true, status_};
}

void Match::update(float dt) {
    if (phase_ != TurnPhase::UnoCall) {
        return;
    }
    unoTimer_ -= dt;
    if (unoTimer_ > 0.0f) {
        return;
    }
    unoTimer_ = 0.0f;
    drawMany(kHumanIndex, 2);
    players_[kHumanIndex].calledUno = false;
    setStatus("超时未叫 UNO，罚摸两张");
    phase_ = TurnPhase::Play;
    advanceTurn();
}

void Match::drawMany(int playerIndex, int count) {
    for (int i = 0; i < count; ++i) {
        try {
            players_[playerIndex].hand.push_back(deck_.draw());
        } catch (const std::exception&) {
            break;
        }
    }
    players_[playerIndex].calledUno = false;
}

bool Match::handHasDrawTwo(int playerIndex) const {
    for (const Card& card : players_[playerIndex].hand) {
        if (card.rank == Rank::DrawTwo) {
            return true;
        }
    }
    return false;
}

void Match::setStatus(std::string text) {
    status_ = std::move(text);
}

bool Match::loadFrom(const SaveData& data, std::string& error) {
    if (data.discardPile.empty()) {
        error = "存档缺少弃牌";
        return false;
    }
    if (data.current < 0 || data.current >= kPlayerCount) {
        error = "存档中的当前玩家无效";
        return false;
    }
    players_[0] = Player{"你", true, data.hands[0], false};
    for (int i = 1; i < kPlayerCount; ++i) {
        players_[i] = Player{kAiNames[i - 1], false, data.hands[i], false};
    }
    deck_.setCards(data.drawPile, data.discardPile);
    current_ = data.current;
    direction_ = data.direction == -1 ? -1 : 1;
    currentColor_ = data.currentColor;
    phase_ = data.phase;
    pendingDraw_ = data.pendingDraw;
    pendingSkip_ = data.pendingSkip;
    pendingDrawTwoStack_ = data.pendingDrawTwoStack;
    unoTimer_ = data.unoTimer;
    winner_ = data.winner;
    drawnCard_.reset();
    pendingWildPlayer_ = -1;
    seed_ = 0;
    setStatus("已读取存档");
    return true;
}

}  // namespace uno
