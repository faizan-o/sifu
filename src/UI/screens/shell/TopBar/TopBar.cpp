/* TopBar.cpp */
#include "TopBar.h"
#include "../../../components/shared/buttons/Button.h"
#include "../../../components/shared/text/Text.h"
#include "../../../components/shared/constants/Colors.h"
#include "../../../components/shared/constants/MyDecksConstants.h"
#include <imgui.h>

void TopBar()
{
    const float k = TextScale();
    const float width = ImGui::GetWindowSize().x;
    const float height = Constants::TopBarHeight * k;

    // white strip
    const ImVec2 wp = ImGui::GetWindowPos();
    ImGui::GetWindowDrawList()->AddRectFilled(
        wp, ImVec2(wp.x + width, wp.y + height),
        ImGui::ColorConvertFloat4ToU32(Colors::White));

    // "+ New deck" on the right
    const ImVec2 buttonSize(119.0f * k, 30.0f * k);
    ImGui::SetCursorPos(ImVec2(width - 24.0f * k - buttonSize.x, (height - buttonSize.y) * 0.5f));
    if (Button(Constants::NewDeckLabel.c_str(), ButtonStyle::Primary, buttonSize, 0.70f))
    {
        // TODO: create a deck (needs storage, not built yet)
    }
}
