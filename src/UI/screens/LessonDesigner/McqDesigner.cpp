/* McqDesigner.cpp
 *
 * Multiple choice question designer.
 */

#include "LessonDesigner.h"
#include "DesignerState.h"
#include "../../components/standalone/designer-widgets/DesignerWidgets.h"
#include "../../components/shared/constants/Colors.h"
#include "../../components/shared/fonts/Font.h"

#include <imgui.h>

using namespace UI;

namespace {
    constexpr int MinOptions = 2;
    constexpr int MaxOptions = 6;   // A - F

    ImU32 U32(const ImVec4& c) { return ImGui::ColorConvertFloat4ToU32(c); }

    void SetCorrect(TCard& card, int index) {
        if (card.allowMultiple) {
            card.options[index].correct = !card.options[index].correct;
            return;
        }

        for (int i = 0; i < (int)card.options.size(); i++)
            card.options[i].correct = (i == index);
    }

    // Draws one answer row. Returns true when "Remove" was clicked.
    bool AnswerRow(TCard& card, int index, float width) {
        TAnswerOption& option = card.options[index];
        const float height = S(44.0f);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const ImVec2 max(p.x + width, p.y + height);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        bool remove = false;

        ImGui::PushID(option.id);

        // Background
        const ImVec4 bg = option.correct ? Colors::PrimaryLightBackground : Colors::White;
        const ImVec4 border = option.correct ? WithAlpha(Colors::PrimaryLightColor, 0.35f) : Colors::FieldBorder;
        dl->AddRectFilled(p, max, U32(bg), S(8.0f));
        dl->AddRect(p, max, U32(border), S(8.0f), 0, 1.0f);

        // Correct-answer selector (radio, or checkbox-like when several answers are allowed)
        const ImVec2 radioCenter(p.x + S(22.0f), p.y + height * 0.5f);
        const float radius = S(6.5f);

        ImGui::SetCursorScreenPos(ImVec2(p.x + S(8.0f), p.y));
        if (ImGui::InvisibleButton("##correct", ImVec2(S(28.0f), height)))
            SetCorrect(card, index);
        HandCursorIfHovered();
        if (ImGui::IsItemHovered() && !option.correct)
            dl->AddCircleFilled(radioCenter, radius, U32(WithAlpha(Colors::PrimaryLightColor, 0.15f)));

        dl->AddCircle(radioCenter, radius, U32(Colors::PrimaryLightColor), 0, 1.5f);
        if (option.correct)
            dl->AddCircleFilled(radioCenter, radius, U32(Colors::PrimaryLightColor));

        // "A."
        const char letter[3] = { (char)('A' + index), '.', '\0' };
        const ImVec2 letterSize = MeasureText(letter, Font::Medium, 13.0f);
        DrawLabel(ImVec2(p.x + S(42.0f), p.y + (height - letterSize.y) * 0.5f), letter, 13.0f, Font::Medium, Colors::PrimaryDarkColor);

        // Right side: "Correct answer" or "Remove x"
        const float rightPad = S(16.0f);
        float rightWidth = 0.0f;

        if (option.correct) {
            const char* label = "Correct answer";
            const ImVec2 size = MeasureText(label, Font::Medium, 11.5f);
            rightWidth = size.x;
            DrawLabel(ImVec2(max.x - rightPad - size.x, p.y + (height - size.y) * 0.5f), label, 11.5f, Font::Medium, Colors::PrimaryLightColor);
        }
        else if ((int)card.options.size() > MinOptions) {
            const ImVec2 size = MeasureText("Remove", Font::Medium, 11.5f);
            rightWidth = size.x + S(5.0f) + size.y * 0.45f;
            ImGui::SetCursorScreenPos(ImVec2(max.x - rightPad - rightWidth, p.y + (height - size.y) * 0.5f));
            remove = LinkButton("##remove", "Remove", Colors::Gray, 11.5f, true);
        }

        // Answer text
        const float inputX = p.x + S(60.0f);
        const float inputW = (max.x - rightPad - rightWidth - S(12.0f)) - inputX;
        const float frameH = S(13.0f) + S(6.0f) * 2.0f;
        ImGui::SetCursorScreenPos(ImVec2(inputX, p.y + (height - frameH) * 0.5f));
        InlineTextField("##text", option.text, inputW > S(40.0f) ? inputW : S(40.0f), "Type an answer option");

        // Reserve the row in the layout
        ImGui::SetCursorScreenPos(p);
        ImGui::Dummy(ImVec2(width, height));

        ImGui::PopID();
        return remove;
    }
}

// Single answer questions always keep exactly one correct option.
void EnsureOneCorrectAnswer(TCard& card) {
    if (card.allowMultiple || card.options.empty())
        return;

    bool found = false;
    for (TAnswerOption& option : card.options) {
        if (option.correct && found) option.correct = false;
        if (option.correct) found = true;
    }

    if (!found)
        card.options[0].correct = true;
}

void McqDesignerScreen(TCard& card) {
    DesignerState& state = Designer();

    DesignerPageTitle("Multiple choice");
    BeginScrollArea(DesignerFooterHeight());
    BeginPanel("##mcq_panel");

    const float width = ImGui::GetContentRegionAvail().x;

    // ---- Question ---------------------------------------------------------
    FieldLabel("Question");
    TextField("##question", card.question, width, "Type your question");
    Gap(12.0f);

    // ---- Answer options ---------------------------------------------------
    SectionLabel("ANSWER OPTIONS");
    Hint(card.allowMultiple
        ? "Select every correct answer."
        : "Select the circle next to the correct answer.");
    Gap(6.0f);

    int removeIndex = -1;
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(S(8.0f), S(10.0f)));
    for (int i = 0; i < (int)card.options.size(); i++) {
        if (AnswerRow(card, i, width))
            removeIndex = i;
    }
    ImGui::PopStyleVar();

    if (removeIndex >= 0) {
        card.options.erase(card.options.begin() + removeIndex);
        EnsureOneCorrectAnswer(card);
    }

    Gap(8.0f);

    // ---- Add option / Question image --------------------------------------
    const float rowStartX = ImGui::GetCursorPosX();
    const bool canAdd = (int)card.options.size() < MaxOptions;

    if (FlatButton("+ Add option", ImVec2(S(120.0f), S(36.0f)), ButtonKind::Neutral, false, canAdd))
        card.options.push_back({ state.lesson.NewId(), "", false });

    const char* imageLabel = card.showImage ? "- Question image" : "+ Question image";
    const float imageW = S(150.0f);
    ImGui::SameLine(rowStartX + width - imageW);
    if (FlatButton(imageLabel, ImVec2(imageW, S(36.0f)), ButtonKind::Neutral))
        card.showImage = !card.showImage;

    if (card.showImage) {
        Gap(8.0f);
        FieldLabel("Question image");
        TextField("##image_path", card.imagePath, width, "Path to a PNG or JPG file, e.g. assets/images/ramp.png");
    }

    // ---- Explanation ------------------------------------------------------
    if (card.showExplanation) {
        Gap(12.0f);
        FieldLabel("Answer explanation \xC2\xB7 optional");
        TextField("##explanation", card.explanation, width, "", 70.0f);
    }

    EndPanel();
    EndScrollArea();

    DesignerFooter("Preview question");
}
