/* CardTypePicker.cpp
 *
 * "Choose a card type" screen, shown after "+ Add new card".
 */

#include "LessonDesigner.h"
#include "DesignerState.h"
#include "../../components/standalone/designer-widgets/DesignerWidgets.h"
#include "../../components/shared/constants/Colors.h"
#include "../../components/shared/fonts/Font.h"

#include <imgui.h>

using namespace UI;

namespace {

    struct CardTypeInfo {
        CardType type;
        const char* badge;          // text in the small pill
        const char* title;
        const char* description;
        vector<string> example;     // example line; several parts are joined with arrows
        const char* button;
    };

    const CardTypeInfo CardTypes[] = {
        { CardType::Explanation, "Aa", "Text / explanation",
          "Introduce an idea. Add rich text and images to make it clear.",
          { "Clear ideas, beautifully explained." }, "Add text card" },

        { CardType::MultipleChoice, "A B", "Multiple choice",
          "Check understanding with questions and instant feedback.",
          { "Which force changes motion?" }, "Add question" },

        { CardType::Ordering, "1 2", "Drag-and-drop ordering",
          "Help students find the sequence by putting ideas in order.",
          { "Observe", "Predict", "Experiment" }, "Add ordering card" },

        { CardType::FillBlank, "{ }", "Fill in the blanks",
          "Leave gaps in a piece of code. Students drag the right parts into them.",
          { "int __ = 10;" }, "Add blanks card" },

        { CardType::Grid, "<>", "Collect the gems",
          "Students complete a short program that leads a character to every gem.",
          { "move forward", "collect gem" }, "Add gem card" },

        { CardType::TimeBomb, "0:30", "Time bomb",
          "Quick questions against the clock. Stop the bomb before it goes off.",
          { "5 questions", "30 seconds" }, "Add time bomb" },

        { CardType::Predict, "x = ?", "Predict the program",
          "Code runs line by line. Students say what happens at each breakpoint.",
          { "x = x + 2;", "x is 7" }, "Add prediction" },

        { CardType::Circuit, "0 1", "Build the circuit",
          "You give the truth table, students connect AND, OR and NOT gates.",
          { "A, B", "AND", "Q" }, "Add circuit" },
    };

    void Badge(const CardTypeInfo& info) {
        const float px = 10.5f;
        const ImVec2 textSize = MeasureText(info.badge, Font::Bold, px);
        const ImVec2 pad(S(9.0f), S(4.0f));
        const ImVec2 size(textSize.x + pad.x * 2.0f, textSize.y + pad.y * 2.0f);

        const ImVec2 p = ImGui::GetCursorScreenPos();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y), ImGui::ColorConvertFloat4ToU32(Colors::PrimaryLightBackground), S(4.0f));

        DrawLabel(ImVec2(p.x + pad.x, p.y + pad.y), info.badge, px, Font::Bold, Colors::PrimaryLightColor);

        ImGui::Dummy(size);
    }

    void ExampleBox(const vector<string>& parts) {
        const float width = ImGui::GetContentRegionAvail().x;
        const float height = S(40.0f);
        const float px = 13.0f;

        const ImVec2 p = ImGui::GetCursorScreenPos();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(p, ImVec2(p.x + width, p.y + height), ImGui::ColorConvertFloat4ToU32(Colors::WindowBackground), S(6.0f));

        float x = p.x + S(16.0f);
        for (size_t i = 0; i < parts.size(); i++) {
            const ImVec2 size = MeasureText(parts[i], Font::Medium, px);
            const float y = p.y + (height - size.y) * 0.5f;
            DrawLabel(ImVec2(x, y), parts[i], px, Font::Medium, Colors::PrimaryDarkColor);
            x += size.x;

            if (i + 1 < parts.size()) {
                const float arrow = size.y * 0.55f;
                DrawArrowRight(dl, ImVec2(x + S(10.0f) + arrow * 0.5f, p.y + height * 0.5f), arrow,
                    ImGui::ColorConvertFloat4ToU32(Colors::PrimaryDarkColor));
                x += arrow + S(20.0f);
            }
        }

        ImGui::Dummy(ImVec2(width, height));
    }

    void CardTypeTile(const CardTypeInfo& info, ImVec2 size) {
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Colors::White);
        ImGui::PushStyleColor(ImGuiCol_Border, Colors::BorderColor);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, S(12.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 1.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(S(22.0f), S(18.0f)));

        ImGui::BeginChild(info.title, size,
            ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        ImGui::PopStyleVar(3);
        ImGui::PopStyleColor(2);

        Badge(info);
        Gap(8.0f);
        UI::Text(info.title, 18.0f, Font::Bold, Colors::PrimaryDarkColor);
        Gap(2.0f);
        UI::Text(info.description, 12.0f, Font::Regular, Colors::Gray, true);
        Gap(8.0f);
        ExampleBox(info.example);
        Gap(8.0f);

        if (FlatButton(info.button, ImVec2(S(160.0f), S(34.0f)), ButtonKind::Primary, true))
            AddCard(info.type);

        ImGui::EndChild();
    }
}

void CardTypePickerScreen() {
    DesignerPageTitle("Choose a card type");
    UI::Text("Every great deck is a mix of discovery and practice.", 12.5f, Font::Regular, Colors::Gray, true);
    Gap(12.0f);

    BeginScrollArea(0.0f);

    const float gap = S(18.0f);
    const float width = ImGui::GetContentRegionAvail().x;
    const ImVec2 tileSize((width - gap) * 0.5f, S(236.0f));

    const int count = (int)(sizeof(CardTypes) / sizeof(CardTypes[0]));
    for (int i = 0; i < count; i++) {
        if (i % 2 == 1)
            ImGui::SameLine(0.0f, gap);
        else if (i > 0)
            ImGui::Dummy(ImVec2(0.0f, gap - ImGui::GetStyle().ItemSpacing.y * 2.0f));

        CardTypeTile(CardTypes[i], tileSize);
    }

    Gap(14.0f);
    Hint("Not sure where to start? Begin with an explanation, then add a question.");

    EndScrollArea();
}
