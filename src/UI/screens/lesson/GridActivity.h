/* GridActivity.h
 *
 * The student's side of a "collect the gems" card: the grid, the prepared
 * program with empty lines, and the commands to drag into them.
 */
#pragma once

#include <vector>

#include "../../../types/GridWorld.h"

struct GridProgram {
    std::vector<int> commands;     // a GridCommand for every line of the card, -1 = empty
    bool running = false;
    float time = 0.0f;             // seconds since it was started
};

// Every line has a command.
bool IsProgramFilled(const TCard& card, const GridProgram& program);

// The character has arrived.
bool IsProgramFinished(const TCard& card, const GridProgram& program);

// Draws everything below `y`, returns the y below it. The character is at the
// start, on its way, or (when `submitted`) where the program ended.
float GridActivity(const TCard& card, GridProgram& program, bool submitted, float x, float y, float w);
