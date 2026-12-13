/* GridWorld.h
 *
 * The rules of a "collect the gems" card. The teacher prepares a program with
 * empty lines and loops, the student fills the lines with commands:
 *
 *   1  ______
 *   2  while tile ahead
 *   3      ______
 *
 * Cells count from 0 at the top left.
 */
#pragma once

#include <algorithm>
#include <bitset>
#include <vector>

#include "types.h"

inline constexpr int MinGridColumns = 2;
inline constexpr int MinGridRows = 1;
inline constexpr int MaxGridColumns = 8;
inline constexpr int MaxGridRows = 6;
inline constexpr int MaxGems = 8;
inline constexpr int MaxGridBlanks = 8;            // lines for students to fill

inline constexpr int GridCharacterCount = 3;
inline const char* const GridCharacterNames[GridCharacterCount] = { "Ember", "Bit", "Pip" };
inline const char* const GridCharacterWords[GridCharacterCount] = { "fox", "robot", "frog" };   // in the course file

// Indexes of TCard::facing, clockwise
inline const char* const GridFacingWords[4] = { "right", "down", "left", "up" };
inline constexpr int GridFacingX[4] = { 1, 0, -1, 0 };
inline constexpr int GridFacingY[4] = { 0, 1, 0, -1 };

enum GridCommand { MoveForward, TurnLeft, TurnRight, CollectGem, GridCommandCount };
inline const char* const GridCommandVerbs[GridCommandCount] = { "move", "turn", "turn", "collect" };
inline const char* const GridCommandRests[GridCommandCount] = { "forward", "left", "right", "gem" };

// The world after one command.
struct GridFrame {
    TGridCell cell;
    int facing = 0;
    int line = -1;                     // the line that was carried out, -1 = the start
    unsigned gems = 0;                 // one bit for every collected gem
};

struct GridWalk {
    std::vector<GridFrame> frames;     // from the start to the end (only the end when not recorded)
    bool hitEdge = false;              // "move forward" without a tile ahead
    bool endless = false;              // a loop would go on forever
    bool won = false;                  // every gem is collected
};

inline int GemAt(const TCard& card, const TGridCell& cell) {
    const auto it = std::find(card.gems.begin(), card.gems.end(), cell);
    return it == card.gems.end() ? -1 : (int)(it - card.gems.begin());
}

inline int GemCount(unsigned gems) { return (int)std::bitset<32>(gems).count(); }

inline int BlankCount(const TCard& card) {
    return (int)std::count_if(card.gridLines.begin(), card.gridLines.end(), [](GridLine line) { return line != GridLine::While; });
}

// What a card without lines gets.
inline std::vector<GridLine> DefaultGridLines() {
    return { GridLine::Blank, GridLine::While, GridLine::Inside, GridLine::Inside, GridLine::Blank };
}

// `commands` has one GridCommand for every line of the card (-1 = empty). Ends with
// the last gem, at the edge, in an endless loop, or after the last line.
inline GridWalk RunGrid(const TCard& card, const std::vector<int>& commands, bool record = true) {
    GridWalk walk;
    GridFrame now;
    now.cell = card.start;
    now.facing = card.facing;
    if (record)
        walk.frames.push_back(now);

    const auto ahead = [&] { return TGridCell{ now.cell.x + GridFacingX[now.facing], now.cell.y + GridFacingY[now.facing] }; };
    const auto tileAhead = [&] {
        const TGridCell cell = ahead();
        return cell.x >= 0 && cell.y >= 0 && cell.x < card.gridColumns && cell.y < card.gridRows;
    };
    // False when the program stops here.
    const auto step = [&](int line) {
        const int command = line < (int)commands.size() ? commands[line] : -1;
        if (command < 0)
            return true;
        if (command == MoveForward) {
            if (!tileAhead()) {
                walk.hitEdge = true;
                return false;
            }
            now.cell = ahead();
        }
        else if (command == TurnRight) now.facing = (now.facing + 1) % 4;
        else if (command == TurnLeft)  now.facing = (now.facing + 3) % 4;
        else {
            const int gem = GemAt(card, now.cell);
            if (gem >= 0)
                now.gems |= 1u << gem;
        }
        now.line = line;
        if (record)
            walk.frames.push_back(now);
        walk.won = !card.gems.empty() && now.gems == (1u << card.gems.size()) - 1;
        return !walk.won;
    };

    const std::vector<GridLine>& lines = card.gridLines;
    bool going = true;
    for (int i = 0; i < (int)lines.size() && going; i++) {
        if (lines[i] != GridLine::While) {
            going = step(i);
            continue;
        }
        int end = i + 1;
        while (end < (int)lines.size() && lines[end] == GridLine::Inside)
            end++;

        // The same place, direction and gems for a second time: nothing new can happen.
        std::bitset<MaxGridColumns * MaxGridRows * 4> seen;
        unsigned gems = now.gems;
        while (going && tileAhead()) {
            if (gems != now.gems) {
                gems = now.gems;
                seen.reset();
            }
            const int state = (now.cell.y * MaxGridColumns + now.cell.x) * 4 + now.facing;
            if (seen[state]) {
                walk.endless = true;
                going = false;
                break;
            }
            seen[state] = true;
            for (int line = i + 1; line < end && going; line++)
                going = step(line);
        }
        i = end - 1;
    }
    if (!record)
        walk.frames.push_back(now);
    return walk;
}

// Tries every way to fill the lines. `commands` is the first one that works.
// This can take a second, so it can be done in parts: each call goes on from `way`
// and makes at most `tries` tries. `way` is -1 when there are none left.
inline bool SolveGrid(const TCard& card, std::vector<int>& commands, int& way, int tries) {
    commands.assign(card.gridLines.size(), -1);
    std::vector<int> blanks;
    for (int i = 0; i < (int)card.gridLines.size(); i++)
        if (card.gridLines[i] != GridLine::While)
            blanks.push_back(i);
    if (blanks.empty() || (int)blanks.size() > MaxGridBlanks || card.gems.empty()) {
        way = -1;
        return false;
    }

    const int ways = 1 << (2 * (int)blanks.size());        // 4 commands for every line
    for (; way < ways && tries > 0; way++, tries--) {
        for (int i = 0; i < (int)blanks.size(); i++)
            commands[blanks[i]] = (way >> (2 * i)) & 3;
        if (RunGrid(card, commands, false).won)
            return true;
    }
    if (way >= ways)
        way = -1;
    return false;
}

// Moves the start into the grid and removes gems that are outside, double or on
// the start. Returns how many gems were removed.
inline int FitToGrid(TCard& card) {
    card.start.x = std::clamp(card.start.x, 0, card.gridColumns - 1);
    card.start.y = std::clamp(card.start.y, 0, card.gridRows - 1);
    std::vector<TGridCell> kept;
    for (const TGridCell& gem : card.gems) {
        const bool inside = gem.x >= 0 && gem.y >= 0 && gem.x < card.gridColumns && gem.y < card.gridRows;
        if (inside && !(gem == card.start) && std::find(kept.begin(), kept.end(), gem) == kept.end() && (int)kept.size() < MaxGems)
            kept.push_back(gem);
    }
    const int removed = (int)(card.gems.size() - kept.size());
    card.gems = kept;
    return removed;
}
