/* CircuitDesigner.cpp
 *
 * "Build the circuit" designer: the names of the inputs and outputs, and the
 * truth table the student's circuit has to match.
 */

#include "LessonDesigner.h"
#include "DesignerState.h"
#include "../../../types/Circuit.h"
#include "../../components/standalone/designer-widgets/DesignerWidgets.h"
#include "../../components/shared/constants/Colors.h"
#include "../../components/shared/fonts/Font.h"

#include <string>
#include <imgui.h>

using namespace UI;

namespace {
    ImU32 U32(const ImVec4& c) { return ImGui::ColorConvertFloat4ToU32(c); }

    int CountDropdown(const char* id, int count, int max, float width) {
        static const char* const Counts[] = { "1", "2", "3", "4" };
        int index = count - 1;
        Dropdown(id, index, Counts, max, width);
        return index + 1;
    }

    void CenteredText(const string& text, float x, float y, float px, ImFont* font, const ImVec4& color, float maxWidth) {
        const string fitted = FitLabel(text, font, px, maxWidth);
        const ImVec2 size = MeasureText(fitted, font, px);
        DrawLabel(ImVec2(x - size.x * 0.5f, y - size.y * 0.5f), fitted, px, font, color);
    }

    // The inputs are given, a click on an output switches it between 0 and 1.
    void TruthTable(TCard& card) {
        const int inputs = (int)card.circuitInputs.size(), outputs = (int)card.circuitOutputs.size();
        const float columnW = S(64.0f), rowH = S(28.0f), gap = S(14.0f);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float outputX = p.x + inputs * columnW + gap;
        const ImVec2 size(inputs * columnW + gap + outputs * columnW, (CircuitRows(card) + 1) * rowH);
        ImDrawList* dl = ImGui::GetWindowDrawList();

        dl->AddRectFilled(p, ImVec2(p.x + inputs * columnW, p.y + size.y), U32(Colors::Neutral), S(8.0f));
        dl->AddRectFilled(ImVec2(outputX, p.y), ImVec2(p.x + size.x, p.y + size.y), U32(Colors::PrimaryLightBackground), S(8.0f));
        for (int i = 0; i < inputs; i++)
            CenteredText(InputName(card, i), p.x + (i + 0.5f) * columnW, p.y + rowH * 0.5f, 12.0f, Font::Bold, Colors::PrimaryDarkColor, columnW - S(8.0f));
        for (int o = 0; o < outputs; o++)
            CenteredText(OutputName(card, o), outputX + (o + 0.5f) * columnW, p.y + rowH * 0.5f, 12.0f, Font::Bold, Colors::PrimaryLightColor, columnW - S(8.0f));

        for (int row = 0; row < CircuitRows(card); row++) {
            const float y = p.y + (row + 1) * rowH;
            for (int i = 0; i < inputs; i++)
                CenteredText(std::to_string(InputValue(card, row, i)), p.x + (i + 0.5f) * columnW, y + rowH * 0.5f, 12.0f, Font::Regular, Colors::Gray, columnW);
            for (int o = 0; o < outputs; o++) {
                char& value = card.circuitOutputs[o].values[row];
                const ImVec2 cell(outputX + o * columnW + S(10.0f), y + S(2.0f));
                const ImVec2 cellSize(columnW - S(20.0f), rowH - S(4.0f));
                ImGui::PushID(row * MaxCircuitOutputs + o);
                ImGui::SetCursorScreenPos(cell);
                if (ImGui::InvisibleButton("##value", cellSize))
                    value = value == '1' ? '0' : '1';
                HandCursorIfHovered();
                const bool hovered = ImGui::IsItemHovered();
                ImGui::PopID();
                const bool on = value == '1';
                const ImVec2 max(cell.x + cellSize.x, cell.y + cellSize.y);
                dl->AddRectFilled(cell, max, U32(on ? Colors::PrimaryLightColor : Colors::White), S(6.0f));
                if (hovered)
                    dl->AddRect(cell, max, U32(Colors::PrimaryLightColor), S(6.0f), 0, S(1.5f));
                CenteredText(on ? "1" : "0", (cell.x + max.x) * 0.5f, (cell.y + max.y) * 0.5f, 12.0f, Font::Bold,
                    on ? Colors::White : Colors::PrimaryDarkColor, cellSize.x);
            }
        }
        ImGui::SetCursorScreenPos(p);
        ImGui::Dummy(size);
    }
}

void CircuitDesignerScreen(TCard& card) {
    DesignerPageTitle("Build the circuit");
    BeginScrollArea(DesignerFooterHeight());
    BeginPanel("##circuit_panel");

    const float width = ImGui::GetContentRegionAvail().x;

    FieldLabel("Exercise title");
    TextField("##exercise_title", card.heading, width, "Build a circuit that does this");
    Gap(10.0f);

    FieldLabel("Instructions \xC2\xB7 optional");
    TextField("##instructions", card.instructions, width, "Connect gates so that the circuit matches the truth table.");
    Gap(10.0f);

    // ---- Names --------------------------------------------------------------
    const float gap = S(10.0f), countW = S(72.0f);
    const float nameW = (width - countW - gap * 4.0f) / 4.0f;
    FieldLabel("Inputs");
    SetInputCount(card, CountDropdown("##input_count", (int)card.circuitInputs.size(), MaxCircuitInputs, countW));
    for (int i = 0; i < (int)card.circuitInputs.size(); i++) {
        ImGui::SameLine(0.0f, gap);
        ImGui::PushID(i);
        TextField("##input_name", card.circuitInputs[i], nameW, string(1, (char)('A' + i)).c_str());
        ImGui::PopID();
    }
    Gap(6.0f);
    FieldLabel("Outputs");
    SetOutputCount(card, CountDropdown("##output_count", (int)card.circuitOutputs.size(), MaxCircuitOutputs, countW));
    for (int i = 0; i < (int)card.circuitOutputs.size(); i++) {
        ImGui::SameLine(0.0f, gap);
        ImGui::PushID(i);
        TextField("##output_name", card.circuitOutputs[i].name, nameW, string(1, (char)('Q' + i)).c_str());
        ImGui::PopID();
    }
    Gap(12.0f);

    // ---- Table --------------------------------------------------------------
    FieldLabel("Truth table");
    Hint("Click the results on the right to switch them between 0 and 1. Every table can be built with AND, OR and NOT.");
    Gap(4.0f);
    TruthTable(card);
    for (int i = 0; i < (int)card.circuitOutputs.size(); i++) {
        const string& values = card.circuitOutputs[i].values;
        if (values.find(values[0] == '1' ? '0' : '1') == string::npos)
            Hint((OutputName(card, i) + " is " + values[0] + " in every row. Is that what you want?").c_str());
    }

    Gap(10.0f);
    CheckToggle("Students can retry this activity", card.allowRetry);

    EndPanel();
    EndScrollArea();

    DesignerFooter("Preview exercise");
}
