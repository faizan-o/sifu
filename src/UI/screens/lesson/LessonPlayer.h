/* LessonPlayer.h
 *
 * Shows the cards of a lesson one by one and records the answers.
 */
#pragma once

#include <imgui.h>

#include "../../../backend/storage/Progress.h"

enum class PlayerEvent {
    None,
    CardChanged,     // another card, or an answer was given: a good moment to save
    Finished         // the last card was finished
};

// Starts at the card with this index. The lesson needs at least one card.
// In a preview nothing is recorded, and questions can be skipped.
void OpenPlayer(const Lesson& lesson, int index, bool preview = false);

PlayerEvent LessonPlayer(const Lesson& lesson);

// Page colour the current card asks for.
ImVec4 PlayerBackground(const Lesson& lesson);
