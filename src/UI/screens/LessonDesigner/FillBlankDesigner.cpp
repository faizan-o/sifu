/* FillBlankDesigner.cpp
 *
 * "Fill in the blanks" designer: code with __ for every blank, the right answer
 * for each of them, and wrong options to choose from as well.
 */

#include "LessonDesigner.h"
#include "DesignerState.h"
#include "../../../types/CodeBlanks.h"
#include "../../components/standalone/designer-widgets/DesignerWidgets.h"
#include "../../components/shared/constants/Colors.h"
#include "../../components/shared/fonts/Font.h"

#include <algorithm>
#include <string>
#include <imgui.h>

using namespace UI;

namespace {
    constexpr int MaxWrongOptions = 6;

    ImU32 U32(const ImVec4& c) { return ImGui::ColorConvertFloat4ToU32(c); }

    // Keeps every answer with its blank when blanks are typed or deleted above it.
    void MatchAnswers(TCard& card, const string& before) {
        const int oldCount = (int)card.blanks.size();
        const int newCount = CountBlanks(card.code);
        size_t same = 0;
        while (same < before.size() && same < card.code.size() && before[same] == card.code[same])
            same++;
        const int at = std::min({ CountBlanks(before.substr(0, same)), oldCount, newCount });

        if (newCount < oldCount) {
            card.blanks.erase(card.blanks.begin() + at, card.blanks.begin() + at + (oldCount - newCount));
        }
        else {
            for (int i = oldCount; i < newCount; i++)
                card.blanks.insert(card.blanks.begin() + at, { Designer().course.NewId(), "" });
        }
    }

    // One option with a badge in front. True when "Remove" was pressed.
    bool OptionRow(TOrderItem& option, const string& badgeText, const char* hint, bool removable, float width) {
        const float height = S(44.0f);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const ImVec2 max(p.x + width, p.y + height);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImGui::PushID(option.id);
        dl->AddRectFilled(p, max, U32(Colors::Neutral), S(8.0f));

        const float badge = S(22.0f);
        const ImVec2 badgeMin(p.x + S(12.0f), p.y + (height - badge) * 0.5f);
        const ImVec2 badgeMax(badgeMin.x + badge, badgeMin.y + badge);
        if (removable) {
            DrawCross(dl, ImVec2(badgeMin.x + badge * 0.5f, badgeMin.y + badge * 0.5f), S(7.0f), U32(Colors::Gray));
        }
        else {
            dl->AddRectFilled(badgeMin, badgeMax, U32(Colors::PrimaryLightBackground), S(5.0f));
            const ImVec2 size = MeasureText(badgeText, Font::Bold, 11.0f);
            DrawLabel(ImVec2(badgeMin.x + (badge - size.x) * 0.5f, badgeMin.y + (badge - size.y) * 0.5f),
                badgeText, 11.0f, Font::Bold, Colors::PrimaryLightColor);
        }

        bool remove = false;
        float right = max.x - S(16.0f);
        if (removable) {
            const ImVec2 size = MeasureText("Remove", Font::Medium, 11.5f);
            right -= size.x + S(5.0f) + size.y * 0.45f;
            ImGui::SetCursorScreenPos(ImVec2(right, p.y + (height - size.y) * 0.5f));
            remove = LinkButton("##remove", "Remove", Colors::Gray, 11.5f, true);
            right -= S(12.0f);
        }

        const float inputX = badgeMax.x + S(8.0f);
        const float frameH = S(13.0f) + S(6.0f) * 2.0f;
        ImGui::SetCursorScreenPos(ImVec2(inputX, p.y + (height - frameH) * 0.5f));
        InlineTextField("##text", option.text, std::max(right - inputX, S(40.0f)), hint);

        ImGui::SetCursorScreenPos(p);
        ImGui::Dummy(ImVec2(width, height));
        ImGui::PopID();
        return remove;
    }
}

void FillBlankDesignerScreen(TCard& card) {
    DesignerPageTitle("Fill in the blanks");
    BeginScrollArea(DesignerFooterHeight());
    BeginPanel("##fill_blank_panel");

    const float width = ImGui::GetContentRegionAvail().x;

    FieldLabel("Exercise title");
    TextField("##exercise_title", card.heading, width, "What should this code do?");
    Gap(10.0f);

    FieldLabel("Instructions \xC2\xB7 optional");
    TextField("##instructions", card.instructions, width, "Drag the options into the code.");
    Gap(10.0f);

    // ---- Code -------------------------------------------------------------
    FieldLabel("Code");
    const string before = card.code;
    if (CodeField("##code", card.code, width, 160.0f))
        MatchAnswers(card, before);
    Gap(4.0f);
    Hint("Type __ (two underscores) where students have to fill something in, e.g. int __ = 10;");
    Gap(12.0f);

    // ---- Answers ----------------------------------------------------------
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(S(8.0f), S(10.0f)));
    SectionLabel("RIGHT ANSWERS");
    if (card.blanks.empty())
        Hint("The code has no blanks yet. Each __ gets a field for its answer here.");
    else
        Hint("In the order of the blanks in the code, from top to bottom.");
    bool missing = false;
    for (int i = 0; i < (int)card.blanks.size(); i++) {
        const string number = std::to_string(i + 1);
        OptionRow(card.blanks[i], number, ("What belongs in blank " + number).c_str(), false, width);
        missing = missing || card.blanks[i].text.find_first_not_of(" \t") == string::npos;
    }
    if (missing)
        Hint("Fill in every answer. Until then, students can read this card but not answer it.");
    Gap(4.0f);

    SectionLabel("WRONG OPTIONS");
    Hint("Students see these mixed with the right answers.");
    int removeIndex = -1;
    for (int i = 0; i < (int)card.extras.size(); i++)
        if (OptionRow(card.extras[i], "", "An option that fits nowhere", true, width))
            removeIndex = i;
    ImGui::PopStyleVar();
    if (removeIndex >= 0)
        card.extras.erase(card.extras.begin() + removeIndex);

    if (FlatButton("+ Add wrong option", ImVec2(S(160.0f), S(36.0f)), ButtonKind::Soft, false,
        (int)card.extras.size() < MaxWrongOptions))
        card.extras.push_back({ Designer().course.NewId(), "" });

    Gap(10.0f);
    CheckToggle("Students can retry this activity", card.allowRetry);

    EndPanel();
    EndScrollArea();

    DesignerFooter("Preview exercise");
}
