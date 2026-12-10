/* NavItem.cpp */
#include "NavItem.h"
#include "../layout/Space.h"
#include "../text/Text.h"
#include "../fonts/Font.h"
#include "../constants/Colors.h"

bool NavItem(const char* label, IconType icon, bool active, bool compact, ImVec2 pos, ImVec2 size)
{
    const float k = TextScale();

    ImGui::SetCursorPos(pos);
    const bool clicked = ImGui::InvisibleButton(label, size);
    const bool hovered = ImGui::IsItemHovered();
    if (hovered)
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    // background: white when active, faint white when hovered
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 a = ToScreen(pos);
    const ImVec2 b(a.x + size.x, a.y + size.y);
    if (active)
        dl->AddRectFilled(a, b, ImGui::ColorConvertFloat4ToU32(Colors::White), 9.0f * k);
    else if (hovered)
        dl->AddRectFilled(a, b, ImGui::ColorConvertFloat4ToU32(Colors::WithAlpha(Colors::White, 0.08f)), 9.0f * k);

    const ImVec4 color = active ? Colors::PrimaryDarkColor : Colors::WithAlpha(Colors::White, 0.85f);
    const float centerY = pos.y + size.y * 0.5f;
    const float iconSize = 15.0f * k;

    if (compact)
    {
        Icon(icon, ImVec2(pos.x + size.x * 0.5f, centerY), iconSize, color);

        if (hovered)    // no room for the label, so show it as a tooltip
        {
            ImGui::BeginTooltip();
            ImGui::SetWindowFontScale(0.7f * k);
            ImGui::PushFont(Font::Medium);
            ImGui::TextUnformatted(label);
            ImGui::PopFont();
            ImGui::SetWindowFontScale(1.0f);
            ImGui::EndTooltip();
        }
    }
    else
    {
        Icon(icon, ImVec2(pos.x + 18.0f * k, centerY), iconSize, color);
        Paragraph(label, ImVec2(pos.x, centerY), 38.0f * k, 0.0f, Alignment::LEFT, color, 0.72f,
                  active ? Font::Bold : Font::Medium);
    }

    return clicked;
}
