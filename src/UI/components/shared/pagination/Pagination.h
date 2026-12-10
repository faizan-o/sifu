/* Pagination.h */
#pragma once

#include <imgui.h>

// Page switcher:  <  1  2  3  4  >
// `right` is the window-local point it ENDS at (right edge, vertical center).
// `current` is the page shown (1-based). Returns the page to show after this frame
// (the same number unless the user clicked something).
int Pagination(ImVec2 right, int current, int total, float scale = 1.0f);
