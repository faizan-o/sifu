/* GridDesigner.cpp
 *
 * "Collect the gems" designer: the character, the grid with its gems, and the
 * program with the lines that students fill in.
 */

#include "LessonDesigner.h"
#include "DesignerState.h"
#include "../../../types/GridWorld.h"
#include "../../components/standalone/designer-widgets/DesignerWidgets.h"
#include "../../components/shared/constants/Colors.h"
#include "../../components/shared/fonts/Font.h"
#include "../../components/shared/grid/GridBoard.h"

#include <algorithm>
#include <string>
#include <imgui.h>

using namespace UI;

namespace {
    ImU32 U32(const ImVec4& c) { return ImGui::ColorConvertFloat4ToU32(c); }

    void CharacterPicker(TCard& card) {
        const ImVec2 size(S(104.0f), S(104.0f));
        ImDrawList* dl = ImGui::GetWindowDrawList();
        for (int i = 0; i < GridCharacterCount; i++) {
            if (i > 0)
                ImGui::SameLine(0.0f, S(12.0f));
            ImGui::PushID(i);
            const ImVec2 p = ImGui::GetCursorScreenPos();
            if (ImGui::InvisibleButton("##character", size))
                card.character = i;
            HandCursorIfHovered();
            ImGui::PopID();

            const bool selected = card.character == i;
            const ImVec2 max(p.x + size.x, p.y + size.y);
            dl->AddRectFilled(p, max, U32(selected ? Colors::PrimaryLightBackground : Colors::Neutral), S(10.0f));
            if (selected)
                dl->AddRect(p, max, U32(Colors::PrimaryLightColor), S(10.0f), 0, S(2.0f));
            DrawGridCharacter(dl, i, ImVec2(p.x + size.x * 0.5f, p.y + S(43.0f)), S(54.0f));
            const ImVec2 name = MeasureText(GridCharacterNames[i], Font::Medium, 12.0f);
            DrawLabel(ImVec2(p.x + (size.x - name.x) * 0.5f, max.y - S(10.0f) - name.y),
                GridCharacterNames[i], 12.0f, Font::Medium, Colors::PrimaryDarkColor);
        }
    }

    void SizeDropdown(const char* id, int& value, int min, int max, float width) {
        static const char* const Sizes[] = { "1", "2", "3", "4", "5", "6", "7", "8" };
        int index = value - min;
        if (Dropdown(id, index, Sizes + min - 1, max - min + 1, width))
            value = index + min;
    }

    // Click a cell for a gem, drag the character to another cell.
    void Board(TCard& card, float width) {
        static TGridCell pressed;
        static bool moving = false;

        const float pad = S(22.0f);
        const float cell = std::min({ (width - pad * 2.0f) / card.gridColumns, S(280.0f) / card.gridRows, S(56.0f) });
        const ImVec2 field = ImGui::GetCursorScreenPos();
        const ImVec2 fieldSize(width, cell * card.gridRows + pad * 2.0f);
        const ImVec2 min(field.x + (width - cell * card.gridColumns) * 0.5f, field.y + pad);
        const ImVec2 mouse = ImGui::GetIO().MousePos;

        ImGui::SetCursorScreenPos(min);
        ImGui::InvisibleButton("##board", ImVec2(cell * card.gridColumns, cell * card.gridRows));
        HandCursorIfHovered();

        const TGridCell over{ (int)((mouse.x - min.x) / cell), (int)((mouse.y - min.y) / cell) };
        const bool inside = mouse.x >= min.x && mouse.y >= min.y && over.x < card.gridColumns && over.y < card.gridRows;
        if (ImGui::IsItemActivated()) {
            pressed = over;
            moving = over == card.start;
        }
        if (ImGui::IsItemDeactivated()) {
            if (moving && inside && over == pressed) {
                card.facing = (card.facing + 1) % 4;       // clicked, not dragged
            }
            else if (moving && inside) {
                card.start = over;
                FitToGrid(card);                           // takes away a gem that was there
            }
            else if (!moving && inside && over == pressed) {
                const int gem = GemAt(card, over);
                if (gem >= 0)
                    card.gems.erase(card.gems.begin() + gem);
                else if ((int)card.gems.size() < MaxGems)
                    card.gems.push_back(over);
            }
            moving = false;
        }
        const bool dragging = moving && ImGui::IsItemActive() && !(inside && over == pressed);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        DrawGridField(dl, field, ImVec2(field.x + fieldSize.x, field.y + fieldSize.y), min, cell, S(10.0f));
        DrawGridBoard(dl, card, min, cell);
        if (inside && (dragging || ImGui::IsItemHovered())) {
            const ImVec2 a(min.x + over.x * cell, min.y + over.y * cell);
            dl->AddRect(a, ImVec2(a.x + cell, a.y + cell), U32(Colors::White), cell * 0.12f, 0, S(1.5f));
        }
        const ImVec2 place = dragging ? mouse : ImVec2(min.x + (card.start.x + 0.5f) * cell, min.y + (card.start.y + 0.5f) * cell);
        DrawGridFacing(dl, place, cell, (float)card.facing);
        DrawGridCharacter(dl, card.character, place, cell * 0.62f);
        ImGui::SetCursorScreenPos(field);
        ImGui::Dummy(fieldSize);
    }

    // The lines as students see them, with links to change them.
    void ProgramLines(TCard& card, float width) {
        vector<GridLine>& lines = card.gridLines;
        const float rowH = S(32.0f), blockW = S(150.0f), indent = S(20.0f);
        const bool canAdd = BlankCount(card) < MaxGridBlanks;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        int remove = -1, addAfter = -1;

        for (int i = 0; i < (int)lines.size(); i++) {
            ImGui::PushID(i);
            const ImVec2 p = ImGui::GetCursorScreenPos();
            const float textY = p.y + (rowH - S(12.0f)) * 0.5f - S(1.0f);
            DrawLabel(ImVec2(p.x, textY), std::to_string(i + 1), 12.0f, Font::Regular, Colors::Gray);

            const bool loop = lines[i] == GridLine::While;
            const float x = p.x + S(26.0f) + (lines[i] == GridLine::Inside ? indent : 0.0f);
            const ImVec2 max(x + blockW, p.y + rowH);
            if (loop) {
                dl->AddRectFilled(ImVec2(x, p.y), max, U32(Colors::PrimaryLightBackground), S(6.0f));
                DrawLabel(ImVec2(x + S(12.0f), textY), "while tile ahead", 12.0f, Font::Bold, Colors::PrimaryLightColor);
            }
            else {
                if (lines[i] == GridLine::Inside)
                    dl->AddRectFilled(ImVec2(x - indent, p.y - S(8.0f)), ImVec2(x - indent + S(5.0f), max.y), U32(Colors::PrimaryLightBackground), S(2.0f));
                DrawDashedRect(dl, ImVec2(x, p.y), max, U32(WithAlpha(Colors::Gray, 0.6f)), S(1.3f), S(5.0f));
                DrawLabel(ImVec2(x + S(12.0f), textY), "students fill this in", 11.0f, Font::Regular, Colors::Gray);
            }

            // A loop keeps at least one line inside, the program at least one line.
            const bool next = i + 1 < (int)lines.size() && lines[i + 1] == GridLine::Inside;
            const bool onlyOneInside = lines[i] == GridLine::Inside && lines[i - 1] == GridLine::While && !next;
            const float linkY = p.y + (rowH - S(14.0f)) * 0.5f;
            if (!onlyOneInside && lines.size() > 1) {
                const ImVec2 size = MeasureText("Remove", Font::Medium, 11.5f);
                ImGui::SetCursorScreenPos(ImVec2(p.x + width - size.x - S(5.0f) - size.y * 0.45f, linkY));
                if (LinkButton("##remove", "Remove", Colors::Gray, 11.5f, true))
                    remove = i;
            }
            if (loop && canAdd) {
                ImGui::SetCursorScreenPos(ImVec2(max.x + S(14.0f), linkY));
                if (LinkButton("##inside", "+ Line inside", Colors::PrimaryLightColor, 11.5f))
                    addAfter = i;
            }
            ImGui::SetCursorScreenPos(p);
            ImGui::Dummy(ImVec2(width, rowH));
            ImGui::PopID();
        }

        if (addAfter >= 0) {
            while (addAfter + 1 < (int)lines.size() && lines[addAfter + 1] == GridLine::Inside)
                addAfter++;
            lines.insert(lines.begin() + addAfter + 1, GridLine::Inside);
        }
        else if (remove >= 0) {
            int end = remove + 1;              // a loop goes with everything inside it
            while (lines[remove] == GridLine::While && end < (int)lines.size() && lines[end] == GridLine::Inside)
                end++;
            lines.erase(lines.begin() + remove, lines.begin() + end);
            if (lines.empty())
                lines.push_back(GridLine::Blank);
        }

        if (FlatButton("+ Add line", ImVec2(S(110.0f), S(34.0f)), ButtonKind::Soft, false, canAdd))
            lines.push_back(GridLine::Blank);
        ImGui::SameLine(0.0f, S(10.0f));
        if (FlatButton("+ Add while loop", ImVec2(S(150.0f), S(34.0f)), ButtonKind::Soft, false, canAdd)) {
            lines.push_back(GridLine::While);
            lines.push_back(GridLine::Inside);
        }
    }

    // Says whether the gems can be collected with these lines, and how.
    void Solution(const TCard& card) {
        static TCard checked;
        static bool known = false, solvable = false;
        static int way = 0;                    // how far the search is, see SolveGrid
        static vector<int> commands;
        const bool same = known && checked.gridLines == card.gridLines && checked.gems == card.gems && checked.start == card.start &&
            checked.facing == card.facing && checked.gridColumns == card.gridColumns && checked.gridRows == card.gridRows;
        if (!same) {
            checked = card;
            known = true;
            solvable = false;
            way = 0;
        }
        if (!solvable && way >= 0)
            solvable = SolveGrid(card, commands, way, 800);

        if (card.gems.empty()) {
            Hint("Add at least one gem. Until then, students only see the grid.");
        }
        else if (!solvable && way >= 0) {
            Hint("Checking whether this can be solved...");
        }
        else if (!solvable) {
            UI::Text("This cannot be solved yet: no commands in these lines collect every gem. Add a line or a loop, or move the gems.",
                11.5f, Font::Medium, Colors::Danger, true);
        }
        else {
            string text;
            for (int i = 0; i < (int)commands.size(); i++)
                if (commands[i] >= 0)
                    text += (text.empty() ? "" : ", ") + std::to_string(i + 1) + " " + GridCommandVerbs[commands[i]] + " " + GridCommandRests[commands[i]];
            UI::Text("This can be solved, for example: " + text, 11.5f, Font::Medium, Colors::PrimaryLightColor, true);
        }
    }
}

void GridDesignerScreen(TCard& card) {
    DesignerPageTitle("Collect the gems");
    BeginScrollArea(DesignerFooterHeight());
    BeginPanel("##grid_panel");

    const float width = ImGui::GetContentRegionAvail().x;
    const string name = GridCharacterNames[card.character];

    FieldLabel("Exercise title");
    TextField("##exercise_title", card.heading, width, ("Help " + name + " collect every gem").c_str());
    Gap(10.0f);

    FieldLabel("Instructions \xC2\xB7 optional");
    TextField("##instructions", card.instructions, width, "Drag commands into the empty lines to collect all the gems.");
    Gap(10.0f);

    FieldLabel("Character");
    CharacterPicker(card);
    Gap(10.0f);

    // ---- Grid -------------------------------------------------------------
    const float gap = S(14.0f);
    const float half = (width - gap) * 0.5f;
    const int columns = card.gridColumns, rows = card.gridRows;
    ImGui::BeginGroup();
    FieldLabel("Columns");
    SizeDropdown("##columns", card.gridColumns, MinGridColumns, MaxGridColumns, half);
    ImGui::EndGroup();
    ImGui::SameLine(0.0f, gap);
    ImGui::BeginGroup();
    FieldLabel("Rows");
    SizeDropdown("##rows", card.gridRows, MinGridRows, MaxGridRows, half);
    ImGui::EndGroup();
    if (columns != card.gridColumns || rows != card.gridRows)
        FitToGrid(card);
    Gap(10.0f);

    FieldLabel(("Grid \xC2\xB7 " + std::to_string(card.gems.size()) + " of " + std::to_string(MaxGems) + " gems").c_str());
    Hint(("Click a tile to add or remove a gem. Drag " + name + " to move the start, click " + name + " to turn.").c_str());
    Gap(4.0f);
    Board(card, width);
    Gap(12.0f);

    // ---- Program ----------------------------------------------------------
    FieldLabel("Program");
    Hint("Students drag move forward, turn left, turn right and collect gem into the empty lines. A loop repeats its lines while there is a tile ahead.");
    Gap(4.0f);
    ProgramLines(card, width);
    Gap(6.0f);
    Solution(card);

    Gap(10.0f);
    CheckToggle("Students can retry this activity", card.allowRetry);

    EndPanel();
    EndScrollArea();

    DesignerFooter("Preview exercise");
}
