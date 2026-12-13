/* TimeBombActivity.h
 *
 * The student's side of a "time bomb" card: one question after the other while
 * the fuse burns down.
 */
#pragma once

#include <vector>

#include "../../../types/types.h"

struct BombRun {
    double startedAt = -1.0;                    // ImGui::GetTime(), -1 = not yet
    double pickedAt = -1.0;                     // when the last answer was given
    double endedAt = -1.0;
    bool exploded = false;
    std::vector<int> questions;                 // indexes into card.bombQuestions
    std::vector<std::vector<int>> orders;       // the options of each question as shown
    std::vector<int> picks;                     // the option chosen for each question so far
};

// The card has at least one question students can answer.
bool HasBombQuestions(const TCard& card);

void StartBomb(const TCard& card, BombRun& run);

// Stopped or exploded, and the animation of that is over.
bool IsBombOver(const BombRun& run);

// Every question was answered correctly and in time.
bool IsBombWon(const TCard& card, const BombRun& run);
int BombScore(const TCard& card, const BombRun& run);
int BombSecondsLeft(const TCard& card, const BombRun& run);

// Draws everything below `y` and returns the y below it. When `submitted`, this
// is the list of answers; `reveal` adds the right ones.
float TimeBombActivity(const TCard& card, BombRun& run, bool submitted, bool reveal, float x, float y, float w);
