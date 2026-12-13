/* PredictActivity.h
 *
 * The student's side of a "predict the program" card: the highlight goes through
 * the code and stops at every breakpoint until the student has answered.
 */
#pragma once

#include <string>
#include <vector>

#include "../../../types/types.h"

struct TraceRun {
    bool started = false;
    int step = 0;                          // index into TraceOrder()
    float time = 0.0f;                     // seconds on this line
    std::vector<std::string> answers;      // one for every stop so far
    std::string input;
};

// The highlight waits at a breakpoint for an answer.
bool IsTraceWaiting(const TCard& card, const TraceRun& run);
bool IsTraceOver(const TCard& card, const TraceRun& run);

// Takes over what was typed and goes on. Nothing happens when that is empty.
void AnswerTrace(const TCard& card, TraceRun& run);

int TraceStopCount(const TCard& card);
int TraceScore(const TCard& card, const TraceRun& run);

// Draws everything below `y` and returns the y below it. `reveal` shows the right
// answer next to wrong ones.
float PredictActivity(const TCard& card, TraceRun& run, bool submitted, bool reveal, float x, float y, float w);
