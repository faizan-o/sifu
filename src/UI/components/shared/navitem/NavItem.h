/* NavItem.h */
#pragma once

#include <imgui.h>
#include "../icon/Icon.h"

// One row of the sidebar menu: icon + label.
//   active   -> white background (the page you are on)
//   compact  -> only the icon is shown (label appears as a tooltip on hover)
// `pos` / `size` are window-local. Returns true when clicked.
bool NavItem(const char* label, IconType icon, bool active, bool compact, ImVec2 pos, ImVec2 size);
