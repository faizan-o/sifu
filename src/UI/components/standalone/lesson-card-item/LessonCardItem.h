/* LessonCardItem.h */
#pragma once

#include <imgui.h>
#include "../../../../types/types.h"

struct LessonCardItemResult {
    bool pressed = false;    // mouse went down on the row this frame
    bool dragging = false;   // row is held and the mouse is moving
    ImVec2 min;              // row rectangle in screen space
    ImVec2 max;
};

// One row of the "Lesson structure" list: "01  Title / Card type".
LessonCardItemResult LessonCardItem(const TCard& card, int index, bool selected, float width);
