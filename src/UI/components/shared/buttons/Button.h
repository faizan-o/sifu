/* Button.h */
#pragma once

#include <imgui.h>

enum class ButtonStyle {
    Ghost,      // transparent, dark text
    Primary,    // green
    Secondary,  // yellow
    Soft,       // pale green, green text      (e.g. "Edit")
    Neutral,    // pale gray, dark text        (e.g. "Export")
    Muted,      // paler gray, gray text       (e.g. "Delete")
    White       // white with a thin border    (e.g. "Import deck")
};

// `scale` is optional (1.0 = the size Button always had). Smaller values make smaller buttons.
bool Button(const char* label, ButtonStyle style = ButtonStyle::Primary, ImVec2 size = ImVec2(0, 0), float scale = 1.0f);

// Size the button will have when drawn (useful for right-aligning it).
ImVec2 ButtonSize(const char* label, float scale = 1.0f);
