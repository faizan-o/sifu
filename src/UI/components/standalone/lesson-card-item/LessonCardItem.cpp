/* LessonCardItem.cpp */

#include "LessonCardItem.h"
#include "../designer-widgets/DesignerWidgets.h"
#include "../../shared/constants/Colors.h"
#include "../../shared/fonts/Font.h"

#include <cstdio>

using namespace UI;

LessonCardItemResult LessonCardItem(const TCard& card, int index, bool selected, float width) {
    LessonCardItemResult result;

    const ImVec2 size(width, S(46.0f));
    const ImVec2 p = ImGui::GetCursorScreenPos();

    ImGui::PushID(card.id);
    ImGui::InvisibleButton("##card", size);
    ImGui::PopID();

    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();

    result.pressed = ImGui::IsItemActivated();
    result.dragging = held && ImGui::IsMouseDragging(ImGuiMouseButton_Left, 2.0f);
    result.min = p;
    result.max = ImVec2(p.x + size.x, p.y + size.y);

    if (hovered && !held)
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    if (result.dragging)
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNS);

    ImDrawList* dl = ImGui::GetWindowDrawList();

    ImVec4 bg(0, 0, 0, 0);
    if (selected)       bg = Colors::PrimaryLightBackground;
    else if (hovered)   bg = WithAlpha(Colors::PrimaryLightBackground, 0.5f);
    if (result.dragging) bg = WithAlpha(Colors::PrimaryLightColor, 0.18f);

    if (bg.w > 0.0f)
        dl->AddRectFilled(result.min, result.max, ImGui::ColorConvertFloat4ToU32(bg), S(6.0f));

    char number[8];
    std::snprintf(number, sizeof(number), "%02d", index + 1);

    const ImVec4 numberColor = selected ? Colors::PrimaryLightColor : Colors::Gray;
    DrawLabel(ImVec2(p.x + S(10.0f), p.y + S(8.0f)), number, 11.0f, Font::Medium, numberColor);

    // Keep long titles inside the row.
    dl->PushClipRect(result.min, ImVec2(result.max.x - S(6.0f), result.max.y), true);
    DrawLabel(ImVec2(p.x + S(38.0f), p.y + S(7.0f)), card.title.empty() ? "Untitled card" : card.title,
        12.5f, Font::Medium, Colors::PrimaryDarkColor);
    DrawLabel(ImVec2(p.x + S(38.0f), p.y + S(25.0f)), CardTypeName(card.type),
        10.5f, Font::Regular, Colors::Gray);
    dl->PopClipRect();

    return result;
}
