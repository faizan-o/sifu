/* Pagination.cpp */
#include "Pagination.h"
#include "../icon/Icon.h"
#include "../layout/Space.h"
#include "../text/Text.h"
#include "../fonts/Font.h"
#include "../constants/Colors.h"
#include <algorithm>
#include <string>

int Pagination(ImVec2 right, int current, int total, float scale)
{
    const float k = TextScale();
    const float cell = 24.0f * k;                    // each number / arrow gets a square cell
    const float rounding = 6.0f * k;
    const int cells = total + 2;                     // arrow + numbers + arrow
    const float startX = right.x - cell * cells;
    const float topY = right.y - cell * 0.5f;

    int result = current;
    ImDrawList* dl = ImGui::GetWindowDrawList();

    for (int i = 0; i < cells; i++)
    {
        const ImVec2 pos(startX + cell * i, topY);
        const bool isPrev = (i == 0);
        const bool isNext = (i == cells - 1);
        const int page = i;                          // for number cells: 1..total

        ImGui::PushID(i);
        ImGui::SetCursorPos(pos);
        const bool clicked = ImGui::InvisibleButton("cell", ImVec2(cell, cell));
        const bool hovered = ImGui::IsItemHovered();
        ImGui::PopID();
        if (hovered)
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

        const bool isCurrent = (!isPrev && !isNext && page == current);

        const ImVec2 a = ToScreen(pos);
        if (isCurrent)
            dl->AddRectFilled(a, ImVec2(a.x + cell, a.y + cell), ImGui::ColorConvertFloat4ToU32(Colors::WithAlpha(Colors::PrimaryLightColor, 0.12f)), rounding);
        else if (hovered)
            dl->AddRectFilled(a, ImVec2(a.x + cell, a.y + cell), ImGui::ColorConvertFloat4ToU32(Colors::WithAlpha(Colors::PrimaryDarkColor, 0.07f)), rounding);

        const ImVec2 center(pos.x + cell * 0.5f, pos.y + cell * 0.5f);

        if (isPrev || isNext)
        {
            Icon(isPrev ? IconType::ChevronLeft : IconType::ChevronRight, center, 10.0f * k, Colors::Gray);
            if (clicked)
                result = std::clamp(current + (isPrev ? -1 : 1), 1, total);
        }
        else
        {
            const std::string text = std::to_string(page);
            ImFont* font = isCurrent ? Font::Bold : Font::Medium;
            const ImVec4 color = isCurrent ? Colors::PrimaryLightColor : Colors::Gray;
            const float w = TextSize(text, scale, font).x;
            Paragraph(text, ImVec2(center.x - w * 0.5f, center.y), 0.0f, 0.0f, Alignment::LEFT, color, scale, font);
            if (clicked)
                result = page;
        }
    }

    return result;
}
