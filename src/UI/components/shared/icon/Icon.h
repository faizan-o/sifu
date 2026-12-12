/* Icon.h */
#pragma once

#include <imgui.h>

// Small icons drawn with lines and shapes (no image files / icon font needed).
enum class IconType {
    Decks,
    Design,
    Study,
    Dashboard,
    Explore,
    Progress,
    Settings,
    Search,
    ChevronLeft,
    ChevronRight
};

// `center` is window-local (same as SetCursorPos). `size` is the width/height of the icon's box.
void Icon(IconType type, ImVec2 center, float size, ImVec4 color);
