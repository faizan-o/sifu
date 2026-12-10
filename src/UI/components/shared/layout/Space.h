/* Space.h */
#pragma once

#include <imgui.h>

// Positions given to SetCursorPos() are "window-local" (0,0 = top-left of the current window).
// The draw list (AddRectFilled, AddLine, ...) wants "screen" positions instead.
// This converts one into the other, taking the window's position and scrolling into account.
inline ImVec2 ToScreen(ImVec2 local)
{
    const ImVec2 win = ImGui::GetWindowPos();
    return ImVec2(
        win.x + local.x - ImGui::GetScrollX(),
        win.y + local.y - ImGui::GetScrollY()
    );
}
