/* TopBar.cpp */
#include "TopBar.h"
#include "../../../actions/DeckActions.h"
#include "../../../components/shared/buttons/Button.h"
#include "../../../components/shared/icon/Icon.h"
#include "../../../components/shared/layout/Space.h"
#include "../../../components/shared/text/Text.h"
#include "../../../components/shared/constants/Colors.h"
#include "../../../components/shared/constants/MyDecksConstants.h"
#include "../../../components/standalone/designer-widgets/DesignerWidgets.h"
#include <imgui.h>
#include <string>

namespace {
    // Search box: Enter shows the matching lessons in Explore. Ctrl+K jumps into it.
    void SearchBox(float height)
    {
        static std::string text;

        const float k = TextScale();
        const ImVec2 pos(25.0f * k, (height - 30.0f * k) * 0.5f);
        const ImVec2 size(382.0f * k, 30.0f * k);
        const ImVec2 a = ToScreen(pos);
        ImGui::GetWindowDrawList()->AddRectFilled(a, ImVec2(a.x + size.x, a.y + size.y),
            ImGui::ColorConvertFloat4ToU32(Colors::WindowBackground), 6.0f * k);
        Icon(IconType::Search, ImVec2(pos.x + 17.0f * k, pos.y + size.y * 0.5f), 10.0f * k, Colors::Gray);

        const float fieldH = 13.0f * k + 12.0f * k;
        ImGui::SetCursorPos(ImVec2(pos.x + 22.0f * k, pos.y + (size.y - fieldH) * 0.5f));
        if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_K))
            ImGui::SetKeyboardFocusHere();
        ImGui::PushStyleColor(ImGuiCol_NavCursor, ImVec4(0, 0, 0, 0));      // the whole box is outlined below
        UI::InlineTextField("##topsearch", text, size.x - 80.0f * k, "Search decks, cards, concepts...");
        ImGui::PopStyleColor();
        if (ImGui::IsItemActive())
            ImGui::GetWindowDrawList()->AddRect(a, ImVec2(a.x + size.x, a.y + size.y),
                ImGui::ColorConvertFloat4ToU32(Colors::PrimaryLightColor), 6.0f * k, 0, 1.5f);
        if (ImGui::IsItemDeactivated() && ImGui::IsKeyPressed(ImGuiKey_Enter, false))
        {
            SearchLessonsAction(text);
            text.clear();
        }

        Paragraph("Ctrl K", ImVec2(pos.x + size.x - 48.0f * k, pos.y + size.y * 0.5f), 0.0f, 0.0f,
                  Alignment::LEFT, Colors::Gray, 0.53f);
    }
}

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

    SearchBox(height);

    // "+ New deck" on the right
    const ImVec2 buttonSize(122.0f * k, 30.0f * k);
    const float buttonX = width - 31.0f * k - buttonSize.x;

    // Everything is a file on this computer: there is no online sync.
    const std::string saved = "Saved locally";
    const float savedX = buttonX - 44.0f * k - TextSize(saved, 0.6f).x;
    ImGui::GetWindowDrawList()->AddCircleFilled(ToScreen(ImVec2(savedX - 9.0f * k, height * 0.5f)), 3.2f * k,
        ImGui::ColorConvertFloat4ToU32(Colors::PrimaryLightColor));
    Paragraph(saved, ImVec2(savedX, height * 0.5f), 0.0f, 0.0f, Alignment::LEFT, Colors::PrimaryLightColor, 0.6f);

    ImGui::SetCursorPos(ImVec2(buttonX, (height - buttonSize.y) * 0.5f));
    if (Button(Constants::NewDeckLabel.c_str(), ButtonStyle::Primary, buttonSize, 0.70f))
    {
        NewDeckAction();
    }
}
