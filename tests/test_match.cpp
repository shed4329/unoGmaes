#include "Ai.hpp"
#include "Card.hpp"
#include "Deck.hpp"
#include "Match.hpp"
#include "Rules.hpp"
#include "Save.hpp"

#include <cstdlib>
#include <iostream>
#include <map>
#include <string>

using namespace uno;

namespace {

int gFails = 0;

void expect(bool cond, const std::string& message) {
    if (!cond) {
        std::cerr << "FAIL: " << message << std::endl;
        ++gFails;
    }
}

void testDeckComposition() {
    const auto cards = Deck::standardDeck();
    expect(cards.size() == 108, "standard deck has 108 cards");
    std::map<std::string, int> counts;
    for (const Card& card : cards) {
        counts[card.code()] += 1;
    }
    expect(counts["r0"] == 1, "one red zero");
    expect(counts["r7"] == 2, "two red sevens");
    expect(counts["bs"] == 2, "two blue skips");
    expect(counts["ww"] == 4, "four wilds");
    expect(counts["wf"] == 4, "four wild draw fours");
}

void testParseOriginalCodes() {
    auto skip = parseCard("r10");
    auto reverse = parseCard("y11");
    auto drawTwo = parseCard("g12");
    auto wild = parseCard("r13");
    auto plusFour = parseCard("b14");
    expect(skip && skip->rank == Rank::Skip && skip->color == Color::Red, "parse original skip");
    expect(reverse && reverse->rank == Rank::Reverse, "parse original reverse");
    expect(drawTwo && drawTwo->rank == Rank::DrawTwo, "parse original draw two");
    expect(wild && wild->rank == Rank::Wild, "parse original wild");
    expect(plusFour && plusFour->rank == Rank::WildDrawFour, "parse original +4");
}

void testMatchingRules() {
    const Card top{Color::Red, Rank::N5};
    expect(canPlay(Card{Color::Red, Rank::N9}, top, Color::Red, 0, false), "same color");
    expect(canPlay(Card{Color::Blue, Rank::N5}, top, Color::Red, 0, false), "same rank");
    expect(canPlay(Card{Color::Wild, Rank::Wild}, top, Color::Red, 0, false), "wild always");
    expect(!canPlay(Card{Color::Blue, Rank::N3}, top, Color::Red, 0, false), "mismatch rejected");
    expect(canPlay(Card{Color::Yellow, Rank::DrawTwo}, top, Color::Red, 2, true), "stack +2");
    expect(!canPlay(Card{Color::Red, Rank::N5}, top, Color::Red, 2, true), "cannot play number on +2 stack");
}

void testDealAndTurn() {
    Match match;
    match.start(42);
    expect(match.player(0).hand.size() == 7, "human dealt 7");
    expect(match.player(1).hand.size() == 7, "ai dealt 7");
    const int total = match.deck().drawCount() + static_cast<int>(match.deck().discardPile().size()) +
                      static_cast<int>(match.player(0).hand.size() + match.player(1).hand.size() +
                                       match.player(2).hand.size() + match.player(3).hand.size());
    expect(total == 108, "all 108 cards remain in play");
    expect(match.phase() == TurnPhase::Play || match.phase() == TurnPhase::ChooseColor, "game starts");
}

void testSaveRoundTrip() {
    Match match;
    match.start(7);
    if (match.phase() == TurnPhase::ChooseColor) {
        match.chooseColor(Color::Blue);
    }
    const std::string path = "saves/test-roundtrip.txt";
    std::string error;
    expect(writeSaveFile(path, captureSave(match), error), "write save: " + error);
    SaveData loaded;
    expect(readSaveFile(path, loaded, error), "read save: " + error);
    Match restored;
    expect(restored.loadFrom(loaded, error), "restore match: " + error);
    expect(restored.player(0).hand.size() == match.player(0).hand.size(), "hand size preserved");
    expect(restored.topCard() == match.topCard(), "top card preserved");
    expect(restored.currentColor() == match.currentColor(), "color preserved");
    expect(restored.deck().drawCount() == match.deck().drawCount(), "draw pile preserved");
}

void testHumanMustCallUnoWindow() {
    Match match;
    match.start(99);
    if (match.phase() == TurnPhase::ChooseColor) {
        match.chooseColor(Color::Red);
    }
    // Drive the human until they have two cards or the game ends. This is a smoke path, not a full playout.
    int guard = 0;
    while (match.phase() != TurnPhase::Finished && guard < 400) {
        ++guard;
        if (match.phase() == TurnPhase::ChooseColor) {
            match.chooseColor(chooseAiColor(match, match.currentPlayer()));
            continue;
        }
        if (match.phase() == TurnPhase::UnoCall) {
            expect(match.player(0).hand.size() == 1, "uno window with one card");
            match.callUno();
            continue;
        }
        const int current = match.currentPlayer();
        if (match.phase() == TurnPhase::AfterDraw) {
            auto decision = chooseAiAction(match, current);
            if (decision.type == AiDecision::Type::Play) {
                match.playCardWithColor(current, decision.handIndex, decision.color);
            } else {
                match.passAfterDraw(current);
            }
            continue;
        }
        auto decision = chooseAiAction(match, current);
        if (decision.type == AiDecision::Type::Play) {
            auto result = match.playCardWithColor(current, decision.handIndex, decision.color);
            expect(result.ok, "ai/human play succeeds: " + result.message);
        } else {
            auto result = match.drawCard(current);
            expect(result.ok, "draw succeeds: " + result.message);
        }
    }
    expect(match.phase() == TurnPhase::Finished, "self-play reaches a winner");
    expect(match.winner() >= 0, "winner recorded");
}

}  // namespace

int main() {
    testDeckComposition();
    testParseOriginalCodes();
    testMatchingRules();
    testDealAndTurn();
    testSaveRoundTrip();
    testHumanMustCallUnoWindow();
    if (gFails) {
        std::cerr << gFails << " checks failed" << std::endl;
        return 1;
    }
    std::cout << "all checks passed" << std::endl;
    return 0;
}
