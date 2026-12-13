/* GridActivity.cpp */

#include "GridActivity.h"
#include "../../components/shared/grid/GridBoard.h"
#include "../../components/student/StudentWidgets.h"

#include <algorithm>
#include <cmath>
#include <string>

using std::string;
using std::vector;
using namespace Student;

namespace {
    const float StepSeconds = 0.42f;
    const float EndSeconds = 0.7f;                     // a moment to see the end
    const float BlockW = 132.0f, BlockH = 30.0f;       // a command, and the line it fits into
    const float LineStep = 38.0f;
    const float FieldW = 356.0f, HeaderH = 38.0f;

    ImU32 U32(ImVec4 c) { return ImGui::ColorConvertFloat4ToU32(c); }

    // "move forward", with the first word in bold
    void Command(int command, float x, float y, float border, ImVec4 fill = White) {
        Box(x, y, BlockW, BlockH, fill, 6);
        ImGui::GetWindowDrawList()->AddRect(At(x, y), At(x + BlockW, y + BlockH),
            U32(border > 1.5f ? Teal : UI::WithAlpha(Teal, 0.45f)), UI::S(6.0f), 0, UI::S(border));
        const string verb = GridCommandVerbs[command], rest = GridCommandRests[command];
        const float verbW = LabelWidth(verb, 11.0f, Font::Bold) + 4.0f;
        const float textX = x + (BlockW - verbW - LabelWidth(rest, 11.0f)) * 0.5f;
        Label(verb, textX, y + BlockH * 0.5f, 11.0f, Teal, Font::Bold);
        Label(rest, textX + verbW, y + BlockH * 0.5f, 11.0f, Teal);
    }

    // A block under the mouse: true while it is held, `dropped` when it was let go.
    bool Grab(int id, float x, float y, bool& dropped) {
        ImGui::PushID(id);
        ImGui::SetCursorScreenPos(At(x, y));
        ImGui::InvisibleButton("##block", ImVec2(BlockW * CurrentPage().sx, BlockH * CurrentPage().sy));
        ImGui::PopID();
        if (ImGui::IsItemActive() || ImGui::IsItemHovered())
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        dropped = dropped || ImGui::IsItemDeactivated();
        return ImGui::IsItemActive() || ImGui::IsItemDeactivated();
    }

    // The grid with the character on its way from one frame to the next.
    void World(const TCard& card, const GridWalk& walk, float at, bool shaking, ImVec2 min, float cell) {
        const int last = (int)walk.frames.size() - 1;
        const int index = std::min((int)at, last);
        const GridFrame& from = walk.frames[index];
        const GridFrame& to = walk.frames[std::min(index + 1, last)];
        const float t = index < last ? at - index : 0.0f;

        ImDrawList* dl = ImGui::GetWindowDrawList();
        DrawGridBoard(dl, card, min, cell, t > 0.5f ? to.gems : from.gems);

        ImVec2 p(from.cell.x + (to.cell.x - from.cell.x) * t, from.cell.y + (to.cell.y - from.cell.y) * t);
        if (!(from.cell == to.cell))
            p.y -= std::sin(t * 3.14159f) * 0.12f;         // a little hop
        else if (to.gems != from.gems)
            p.y -= std::sin(t * 3.14159f) * 0.22f;         // a jump for joy
        if (shaking)
            p.x += std::sin((float)ImGui::GetTime() * 40.0f) * 0.05f;

        int turn = to.facing - from.facing;
        if (turn == 3) turn = -1;
        if (turn == -3) turn = 1;
        const ImVec2 center(min.x + (p.x + 0.5f) * cell, min.y + (p.y + 0.5f) * cell);
        DrawGridFacing(dl, center, cell, from.facing + turn * t);
        DrawGridCharacter(dl, card.character, center, cell * 0.62f);
    }
}

bool IsProgramFilled(const TCard& card, const GridProgram& program) {
    if (program.commands.size() != card.gridLines.size())
        return false;
    for (size_t i = 0; i < card.gridLines.size(); i++)
        if (card.gridLines[i] != GridLine::While && program.commands[i] < 0)
            return false;
    return true;
}

bool IsProgramFinished(const TCard& card, const GridProgram& program) {
    return program.time >= (RunGrid(card, program.commands).frames.size() - 1) * StepSeconds + EndSeconds;
}

float GridActivity(const TCard& card, GridProgram& program, bool submitted, float x, float y, float w) {
    vector<int>& commands = program.commands;
    const vector<GridLine>& lines = card.gridLines;
    if (commands.size() != lines.size())
        commands.assign(lines.size(), -1);
    if (program.running)
        program.time += ImGui::GetIO().DeltaTime;

    const Page& page = CurrentPage();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const bool editable = !program.running && !submitted && !card.gems.empty();

    // Where the program is
    const GridWalk walk = RunGrid(card, commands);
    const int last = (int)walk.frames.size() - 1;
    const float at = submitted ? (float)last : program.running ? std::min(program.time / StepSeconds, (float)last) : 0.0f;
    const bool atEnd = program.running && at >= (float)last;
    const GridFrame& now = walk.frames[std::min((int)at, last)];
    const int currentLine = program.running ? walk.frames[std::min((int)at + 1, last)].line : -1;

    // ---- Frame and number of gems ---------------------------------------------------
    const float bodyH = std::max(250.0f, lines.size() * LineStep + 24.0f);
    Box(x, y, w, HeaderH + bodyH, White, 10, true);
    DrawGem(dl, At(x + 22.0f, y + HeaderH * 0.5f), UI::S(17.0f));
    Label(std::to_string(card.gems.size() - GemCount(now.gems)) + " left", x + 37.0f, y + HeaderH * 0.5f, 11.5f, Ink, Font::Bold);
    y += HeaderH;

    // ---- Grid -------------------------------------------------------------------------
    const float cell = std::min({ 312.0f * page.sx / card.gridColumns, 216.0f * page.sy / card.gridRows, 50.0f * page.sx });
    const ImVec2 fieldMin = At(x + 1.0f, y), fieldMax = At(x + FieldW, y + bodyH - 1.0f);
    const ImVec2 board((fieldMin.x + fieldMax.x - cell * card.gridColumns) * 0.5f, (fieldMin.y + fieldMax.y - cell * card.gridRows) * 0.5f);
    DrawGridField(dl, fieldMin, fieldMax, board, cell, UI::S(10.0f), ImDrawFlags_RoundCornersBottomLeft);
    World(card, walk, at, atEnd && (walk.hitEdge || walk.endless), board, cell);

    // ---- The lines of the program --------------------------------------------------------
    const float numberX = x + FieldW + 28.0f;
    const float lineX = numberX + 22.0f, indent = 18.0f;
    vector<ImVec2> places(lines.size());
    float lineY = y + (bodyH - lines.size() * LineStep) * 0.5f + (LineStep - BlockH) * 0.5f;
    for (int i = 0; i < (int)lines.size(); i++) {
        places[i] = ImVec2(lineX + (lines[i] == GridLine::Inside ? indent : 0.0f), lineY);
        LabelCentered(std::to_string(i + 1), numberX, lineY + BlockH * 0.5f, 11.0f, i == currentLine ? Teal : Gray, i == currentLine ? Font::Bold : nullptr);
        lineY += LineStep;
    }
    for (int i = 0; i < (int)lines.size(); i++) {
        if (lines[i] != GridLine::While)
            continue;
        // The bar on the left holds the loop together.
        int end = i;
        while (end + 1 < (int)lines.size() && lines[end + 1] == GridLine::Inside)
            end++;
        Box(lineX, places[i].y, 6.0f, places[end].y + BlockH - places[i].y, Mint, 3);
        Box(lineX, places[i].y, 166.0f, BlockH, Mint, 6);
        const float middle = places[i].y + BlockH * 0.5f;
        UI::DrawUndo(dl, At(lineX + 17.0f, middle), UI::S(11.0f), U32(Teal), true);
        Label("while", lineX + 30.0f, middle, 11.0f, Teal, Font::Bold);
        Label("tile ahead", lineX + 30.0f + LabelWidth("while", 11.0f, Font::Bold) + 5.0f, middle, 11.0f, Teal);
    }

    // ---- Dragging ------------------------------------------------------------------------
    const float paletteY = y + bodyH + 16.0f;
    const float paletteGap = std::min(14.0f, (w - 4 * BlockW) / 3.0f);
    const float paletteX = x + (w - 4 * BlockW - 3 * paletteGap) * 0.5f;
    int held = -1;             // the command under the mouse
    int from = -1;             // the line it was taken from, -1 = a new one
    bool dropped = false;
    if (editable) {
        for (int i = 0; i < GridCommandCount; i++)
            if (Grab(i, paletteX + i * (BlockW + paletteGap), paletteY, dropped))
                held = i;
        for (int i = 0; i < (int)lines.size(); i++) {
            if (commands[i] >= 0 && Grab(100 + i, places[i].x, places[i].y, dropped)) {
                held = commands[i];
                from = i;
            }
        }
    }
    const ImVec2 origin = At(0.0f, 0.0f), mouse = ImGui::GetIO().MousePos;
    const float mouseX = (mouse.x - origin.x) / page.sx, mouseY = (mouse.y - origin.y) / page.sy;
    int target = -1;
    float best = 1e9f;
    for (int i = 0; held >= 0 && i < (int)lines.size(); i++) {
        const float dx = std::fabs(mouseX - places[i].x - BlockW * 0.5f), dy = std::fabs(mouseY - places[i].y - BlockH * 0.5f);
        if (lines[i] != GridLine::While && dx < BlockW * 0.9f && dy < LineStep * 0.75f && dx * 0.1f + dy < best) {
            best = dx * 0.1f + dy;
            target = i;
        }
    }
    // A click on a command puts it into the first empty line.
    const ImVec2 moved = ImGui::GetMouseDragDelta(ImGuiMouseButton_Left, 0.0f);
    if (dropped && from < 0 && target < 0 && std::fabs(moved.x) + std::fabs(moved.y) < UI::S(4.0f)) {
        for (int i = (int)lines.size() - 1; i >= 0; i--)
            if (lines[i] != GridLine::While && commands[i] < 0)
                target = i;
    }

    for (int i = 0; i < (int)lines.size(); i++) {
        if (lines[i] == GridLine::While)
            continue;
        const ImVec2 p = places[i];
        const bool over = i == target && !dropped;
        if (over)
            Box(p.x, p.y, BlockW, BlockH, Mint, 6);
        if (over || commands[i] < 0 || i == from)
            DrawDashedRect(dl, At(p.x, p.y), At(p.x + BlockW, p.y + BlockH), U32(over ? Teal : UI::WithAlpha(Gray, 0.55f)), UI::S(1.4f), UI::S(5.0f));
        if (commands[i] >= 0 && i != from && !over)
            Command(commands[i], p.x, p.y, i == currentLine ? 2.0f : 1.0f, i == currentLine ? Cream : White);
    }
    if (!card.gems.empty())
        for (int i = 0; i < GridCommandCount; i++)
            Command(i, paletteX + i * (BlockW + paletteGap), paletteY, 1.0f, editable ? White : Warm);

    if (held >= 0 && !dropped) {
        ScrollWhileDragging();
        Command(held, mouseX - BlockW * 0.5f, mouseY - BlockH * 0.5f, 2.0f, Mint);
    }
    else if (held >= 0) {
        // Into a line, trading places with what was there, or out of the program
        const int before = target >= 0 ? commands[target] : -1;
        if (from >= 0)
            commands[from] = before;
        if (target >= 0)
            commands[target] = held;
    }
    return paletteY + BlockH + 16.0f;
}
