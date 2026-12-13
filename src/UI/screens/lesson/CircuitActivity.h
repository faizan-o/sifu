/* CircuitActivity.h
 *
 * The student's side of a "build the circuit" card: a canvas for gates and wires,
 * next to the truth table the circuit has to match.
 */
#pragma once

#include "../../../types/Circuit.h"

struct CircuitRun {
    Circuit circuit;
    int row = 0;             // the inputs as they are switched now, as a row of the table
};

// Draws everything below `y` and returns the y below it. When `submitted`, the
// table shows which rows are right.
float CircuitActivity(const TCard& card, CircuitRun& run, bool submitted, float x, float y, float w);
