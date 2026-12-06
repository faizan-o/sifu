/* OrderingDesigner.cpp
 *
 * Drag-and-drop ordering exercise designer. Items are stored in the correct order.
 */

#include "LessonDesigner.h"
#include "DesignerState.h"
#include "../../components/standalone/designer-widgets/DesignerWidgets.h"
#include "../../components/shared/constants/Colors.h"
#include "../../components/shared/fonts/Font.h"

#include <string>
#include <utility>
#include <imgui.h>

using namespace UI;

namespace {
    constexpr int MinItems = 2;
    constexpr int MaxItems = 10;

    ImU32 U32(const ImVec4& c) { return ImGui::ColorConvertFloat4ToU32(c); }

    struct RowResult {
        bool remove = false;
        int moveTo = -1;   // neighbour index to swap with while dragging
    };

    RowResult SequenceRow(TCard& card, int index, float width) {
        RowResult result;
        TOrderItem& item = card.items[index];
        const int count = (int)card.items.size();

        const float height = S(44.0f);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const ImVec2 max(p.x + width, p.y + height);
        ImDrawList* dl = ImGui::GetWindowDrawList();

        ImGui::PushID(item.id);

        // Drag handle: the grip and the number badge. The id is the item's id,
        // so the drag stays attached to the item while it moves through the list.
        const float handleW = S(64.0f);
        ImGui::SetCursorScreenPos(p);
        ImGui::InvisibleButton("##drag", ImVec2(handleW, height));

        const bool dragging = ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left, 2.0f);
        if (ImGui::IsItemHovered() || dragging)
            ImGui::SetMouseCursor(dragging ? ImGuiMouseCursor_ResizeNS : ImGuiMouseCursor_Hand);

        if (dragging) {
            const float mouseY = ImGui::GetIO().MousePos.y;
            if (mouseY < p.y && index > 0)                 result.moveTo = index - 1;
            else if (mouseY > max.y && index < count - 1)  result.moveTo = index + 1;
        }

        // Background
        const ImVec4 bg = dragging ? Colors::PrimaryLightBackground : Colors::Neutral;
        dl->AddRectFilled(p, max, U32(bg), S(8.0f));
        if (dragging)
            dl->AddRect(p, max, U32(WithAlpha(Colors::PrimaryLightColor, 0.4f)), S(8.0f), 0, 1.0f);

        // Grip
        DrawGrip(dl, ImVec2(p.x + S(16.0f), p.y + height * 0.5f), S(12.0f), U32(WithAlpha(Colors::Gray, 0.8f)));

        // Number badge
        const float badge = S(22.0f);
        const ImVec2 badgeMin(p.x + S(32.0f), p.y + (height - badge) * 0.5f);
        dl->AddRectFilled(badgeMin, ImVec2(badgeMin.x + badge, badgeMin.y + badge), U32(Colors::PrimaryLightBackground), S(5.0f));

        const std::string number = std::to_string(index + 1);
        const ImVec2 numberSize = MeasureText(number, Font::Bold, 11.0f);
        DrawLabel(ImVec2(badgeMin.x + (badge - numberSize.x) * 0.5f, badgeMin.y + (badge - numberSize.y) * 0.5f),
            number, 11.0f, Font::Bold, Colors::PrimaryLightColor);

        // "Remove x"
        const float rightPad = S(16.0f);
        float rightWidth = 0.0f;
        if (count > MinItems) {
            const ImVec2 size = MeasureText("Remove", Font::Medium, 11.5f);
            rightWidth = size.x + S(5.0f) + size.y * 0.45f;
            ImGui::SetCursorScreenPos(ImVec2(max.x - rightPad - rightWidth, p.y + (height - size.y) * 0.5f));
            result.remove = LinkButton("##remove", "Remove", Colors::Gray, 11.5f, true);
        }

        // Step text
        const float inputX = p.x + handleW + S(4.0f);
        const float inputW = (max.x - rightPad - rightWidth - S(12.0f)) - inputX;
        const float frameH = S(13.0f) + S(6.0f) * 2.0f;
        ImGui::SetCursorScreenPos(ImVec2(inputX, p.y + (height - frameH) * 0.5f));
        InlineTextField("##text", item.text, inputW > S(40.0f) ? inputW : S(40.0f), "Describe this step");

        ImGui::SetCursorScreenPos(p);
        ImGui::Dummy(ImVec2(width, height));

        ImGui::PopID();
        return result;
    }
}

void OrderingDesignerScreen(TCard& card) {
    DesignerState& state = Designer();

    DesignerPageTitle("Drag-and-drop ordering");
    BeginScrollArea(DesignerFooterHeight());
    BeginPanel("##ordering_panel");

    const float width = ImGui::GetContentRegionAvail().x;

    // ---- Title and instructions --------------------------------------------
    FieldLabel("Exercise title");
    TextField("##exercise_title", card.heading, width, "What should learners put in order?");
    Gap(10.0f);

    FieldLabel("Instructions");
    TextField("##instructions", card.instructions, width, "", 52.0f);
    Gap(12.0f);

    // ---- Sequence ---------------------------------------------------------
    SectionLabel("CORRECT SEQUENCE");
    Hint("Drag to arrange. Items will be shuffled for learners.");
    Gap(6.0f);

    int removeIndex = -1;
    int moveFrom = -1;
    int moveTo = -1;

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(S(8.0f), S(10.0f)));
    for (int i = 0; i < (int)card.items.size(); i++) {
        RowResult row = SequenceRow(card, i, width);
        if (row.remove)
            removeIndex = i;
        if (row.moveTo >= 0) {
            moveFrom = i;
            moveTo = row.moveTo;
        }
    }
    ImGui::PopStyleVar();

    if (moveFrom >= 0)
        std::swap(card.items[moveFrom], card.items[moveTo]);
    else if (removeIndex >= 0)
        card.items.erase(card.items.begin() + removeIndex);

    Gap(8.0f);

    const bool canAdd = (int)card.items.size() < MaxItems;
    if (FlatButton("+ Add item", ImVec2(S(120.0f), S(36.0f)), ButtonKind::Soft, false, canAdd))
        card.items.push_back({ state.lesson.NewId(), "" });

    Gap(10.0f);
    CheckToggle("Students can retry this activity", card.allowRetry);

    EndPanel();
    EndScrollArea();

    DesignerFooter("Preview exercise");
}
