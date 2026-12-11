/* Panel.h */
#pragma once

#include <string>
#include <imgui.h>

// A borderless ImGui window placed at an exact position/size, with no padding.
// It is the multi-window version of BasicScreen: use it when a screen is made of
// several windows side by side (e.g. sidebar + content).
//   scrollable == true  -> mouse wheel scrolls it and a slim scrollbar appears when needed
//   scrollbarColor      -> color of the scrollbar handle (light on dark panels, dark on light ones)
// Always finish with EndPanel(), even if BeginPanel() returned false.
bool BeginPanel(const std::string& name, ImVec2 pos, ImVec2 size, ImVec4 background, bool scrollable, ImVec4 scrollbarColor = ImVec4(0.38f, 0.45f, 0.42f, 0.45f));
void EndPanel();
