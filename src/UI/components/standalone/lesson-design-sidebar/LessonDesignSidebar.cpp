/* LessonDesignSidebar.cpp */

#include <imgui.h>
#include <string>

#include "LessonDesignSidebar.h"
#include "../designer-widgets/DesignerWidgets.h"
#include "../lesson-card-item/LessonCardItem.h"
#include "../../shared/constants/Colors.h"
#include "../../shared/fonts/Font.h"
#include "../../../screens/LessonDesigner/DesignerState.h"

using namespace UI;

namespace {
    inline const string LessonStructure = "LESSON STRUCTURE";
    inline const string AddNewCard = "+ Add new card";
    inline const string DragToReorder = "Drag cards to reorder";
    inline const string DeleteSelected = "Delete selected card";

    constexpr float BottomAreaHeight = 92.0f;

    string CardCount(int count) {
        return std::to_string(count) + (count == 1 ? " card" : " cards");
    }

    // Roughly 100 seconds per card.
    int EstimatedMinutes(int count) {
        return (count * 5 + 2) / 3;
    }

    void CardList(DesignerState& state) {
        const float width = ImGui::GetContentRegionAvail().x;
        const bool showSelection = state.mode == DesignerMode::EditCard;

        int moveFrom = -1;
        int moveTo = -1;

        const int count = (int)state.lesson.cards.size();
        for (int i = 0; i < count; i++) {
            LessonCardItemResult row = LessonCardItem(state.lesson.cards[i], i, showSelection && i == state.selected, width);

            if (row.pressed)
                SelectCard(i);

            // Dragging past a neighbour swaps the two cards. Rows use the card id
            // as their ImGui id, so the drag follows the card to its new place.
            if (row.dragging) {
                const float mouseY = ImGui::GetIO().MousePos.y;
                if (mouseY < row.min.y && i > 0) {
                    moveFrom = i;
                    moveTo = i - 1;
                }
                else if (mouseY > row.max.y && i < count - 1) {
                    moveFrom = i;
                    moveTo = i + 1;
                }
            }
        }

        if (moveFrom >= 0)
            MoveCard(moveFrom, moveTo);
    }
}

void LessonDesignSidebar() {
    DesignerState& state = Designer();
    const int count = (int)state.lesson.cards.size();

    // ---- Lesson summary ---------------------------------------------------
    SectionLabel(LessonStructure.c_str());
    Gap(2.0f);
    UI::Text(state.lesson.name, 18.0f, Font::Bold, Colors::PrimaryDarkColor, true);
    string meta = CardCount(count);     // subject and level are optional
    if (!state.lesson.category.empty()) meta += " \xC2\xB7 " + state.lesson.category;
    if (!state.lesson.level.empty())    meta += " \xC2\xB7 " + state.lesson.level;
    UI::Text(meta, 11.0f, Font::Regular, Colors::Gray, true);
    Gap(10.0f);

    if (FlatButton(AddNewCard.c_str(), ImVec2(ImGui::GetContentRegionAvail().x, S(36.0f)), ButtonKind::Soft))
        OpenCardTypePicker();

    Gap(8.0f);

    // ---- Card list (scrolls on its own) -----------------------------------
    const float listHeight = ImGui::GetContentRegionAvail().y - S(BottomAreaHeight);

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, S(4.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, S(6.0f));
    ImGui::BeginChild("##card_list", ImVec2(0.0f, listHeight > 0.0f ? listHeight : 1.0f));
    CardList(state);
    ImGui::EndChild();
    ImGui::PopStyleVar(2);

    // ---- Footer -----------------------------------------------------------
    Gap(6.0f);
    {
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float lineH = MeasureText(DragToReorder, Font::Regular, 11.0f).y;
        DrawGrip(ImGui::GetWindowDrawList(), ImVec2(p.x + S(4.0f), p.y + lineH * 0.5f), lineH * 0.8f,
            ImGui::ColorConvertFloat4ToU32(Colors::Gray));
        ImGui::SetCursorScreenPos(ImVec2(p.x + S(14.0f), p.y));
        UI::Text(DragToReorder, 11.0f, Font::Regular, Colors::Gray);
    }

    Divider();

    UI::Text(CardCount(count) + " \xC2\xB7 Approx. " + std::to_string(EstimatedMinutes(count)) + " minutes",
        11.0f, Font::Regular, Colors::Gray);
    Gap(2.0f);

    const bool canDelete = state.mode == DesignerMode::EditCard && SelectedCard() != nullptr;
    if (canDelete) {
        if (LinkButton("##delete_card", DeleteSelected.c_str(), Colors::Danger, 11.0f))
            DeleteSelectedCard();
    }
    else {
        UI::Text(DeleteSelected, 11.0f, Font::Medium, WithAlpha(Colors::Danger, 0.35f));
    }
}
