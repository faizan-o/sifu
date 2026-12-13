/* GridBoard.h
 *
 * Draws the grid of a "collect the gems" card, its gems and its characters.
 * Everything is in screen pixels and drawn with shapes, so it is sharp at any size.
 */
#pragma once

#include <imgui.h>

#include "../../../../types/types.h"

// The dark background. Its faint lines continue the grid, which starts at `board`.
void DrawGridField(ImDrawList* dl, ImVec2 min, ImVec2 max, ImVec2 board, float cell, float rounding, ImDrawFlags corners = 0);

// The tiles, and the gems that are not in `collected` (one bit for each).
void DrawGridBoard(ImDrawList* dl, const TCard& card, ImVec2 min, float cell, unsigned collected = 0);

// 0 = Ember the fox, 1 = Bit the robot, 2 = Pip the frog
void DrawGridCharacter(ImDrawList* dl, int character, ImVec2 center, float size);

// The little arrow that shows where the character in this cell is facing.
// `facing` can be between two directions while it turns.
void DrawGridFacing(ImDrawList* dl, ImVec2 center, float cell, float facing);

void DrawGem(ImDrawList* dl, ImVec2 center, float size);
void DrawDashedRect(ImDrawList* dl, ImVec2 min, ImVec2 max, ImU32 color, float thickness, float dash);
