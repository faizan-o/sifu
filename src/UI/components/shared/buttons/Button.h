/* Button.h */
#pragma once

#include <imgui.h>

enum class ButtonStyle {
    Ghost,
    Primary,    
    Secondary,
    Simple
};

bool Button(const char* label, ButtonStyle style = ButtonStyle::Primary, ImVec2 size = ImVec2(0, 0), ImVec2 pos = ImGui::GetCursorPos());