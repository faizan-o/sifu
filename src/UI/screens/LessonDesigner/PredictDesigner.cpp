/* PredictDesigner.cpp
 *
 * "Predict the program" designer: code with breakpoints next to it, and the
 * question and right answers for each breakpoint.
 */

#include "LessonDesigner.h"
#include "DesignerState.h"
#include "../../../types/CodeTrace.h"
#include "../../components/standalone/designer-widgets/DesignerWidgets.h"
#include "../../components/shared/constants/Colors.h"
#include "../../components/shared/fonts/Font.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <imgui.h>

using namespace UI;

namespace {
    ImU32 U32(const ImVec4& c) { return ImGui::ColorConvertFloat4ToU32(c); }

    void SortBreakpoints(TCard& card) {
        std::sort(card.breakpoints.begin(), card.breakpoints.end(), [](const TBreakpoint& a, const TBreakpoint& b) { return a.line < b.line; });
    }

    // Breakpoints stay at their code when lines are added or removed above them.
    void MoveBreakpoints(TCard& card, const string& before) {
        const string& now = card.traceCode;
        size_t same = 0;
        while (same < before.size() && same < now.size() && before[same] == now[same])
            same++;
        const int at = (int)std::count(before.begin(), before.begin() + same, '\n');
        const int lastLine = (int)std::count(now.begin(), now.end(), '\n');
        const int added = lastLine - (int)std::count(before.begin(), before.end(), '\n');
        if (added == 0)
            return;
        const bool atLineStart = same == 0 || before[same - 1] == '\n';

        vector<TBreakpoint> kept;
        for (TBreakpoint point : card.breakpoints) {
            if (point.line > at || (point.line == at && added > 0 && atLineStart))
                point.line = std::clamp(point.line + added, at, lastLine);
            const bool taken = std::any_of(kept.begin(), kept.end(), [&](const TBreakpoint& other) { return other.line == point.line; });
            if (!taken && point.line <= lastLine)
                kept.push_back(point);
        }
        card.breakpoints = kept;
    }

    // "cout << x" asks for the output, "x = 5" and "x += 5" for x.
    TBreakpoint NewBreakpoint(int line, const string& code) {
        TBreakpoint point;
        point.id = Designer().course.NewId();
        point.line = line;
        point.answers.push_back("");
        point.output = code.find("cout") != string::npos || code.find("print") != string::npos;
        const size_t equals = code.find('=');
        if (!point.output && equals != string::npos) {
            const auto letter = [](char c) { return std::isalnum((unsigned char)c) || c == '_'; };
            size_t end = equals;
            while (end > 0 && !letter(code[end - 1]))
                end--;
            size_t start = end;
            while (start > 0 && letter(code[start - 1]))
                start--;
            point.variable = code.substr(start, end - start);
        }
        return point;
    }

    // The code with line numbers. A click next to a line adds or removes a breakpoint.
    void CodeWithBreakpoints(TCard& card, float width) {
        const float gutter = S(54.0f), padding = S(10.0f);         // the padding of CodeField
        PushFontPx(Font::Code, 13.0f);
        const float lineH = ImGui::GetTextLineHeight();
        PopFontPx();

        const vector<string> lines = CodeLines(card.traceCode);
        // Always a little higher than the code, so that it never scrolls away from its numbers
        const float height = std::max((int)lines.size() + 1, 8) * lineH + padding * 2.0f;
        const ImVec2 p = ImGui::GetCursorScreenPos();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(p, ImVec2(p.x + gutter - S(4.0f), p.y + height), U32(Colors::Neutral), S(8.0f));

        int toggle = -1;
        for (int i = 0; i < (int)lines.size(); i++) {
            const float y = p.y + padding + i * lineH;
            const bool set = std::any_of(card.breakpoints.begin(), card.breakpoints.end(), [i](const TBreakpoint& point) { return point.line == i; });
            const bool usable = set || (IsRunnableLine(lines[i]) && (int)card.breakpoints.size() < MaxBreakpoints);
            bool hovered = false;
            if (usable) {
                ImGui::PushID(i);
                ImGui::SetCursorScreenPos(ImVec2(p.x, y));
                if (ImGui::InvisibleButton("##breakpoint", ImVec2(gutter - S(4.0f), lineH)))
                    toggle = i;
                hovered = ImGui::IsItemHovered();
                HandCursorIfHovered();
                ImGui::PopID();
            }
            if (set || hovered)
                dl->AddCircleFilled(ImVec2(p.x + S(13.0f), y + lineH * 0.5f), S(5.0f), U32(WithAlpha(Colors::Danger, set ? 1.0f : 0.35f)));
            const string number = std::to_string(i + 1);
            const ImVec2 size = MeasureText(number, Font::Code, 12.0f);
            DrawLabel(ImVec2(p.x + gutter - S(12.0f) - size.x, y + (lineH - size.y) * 0.5f), number, 12.0f, Font::Code, Colors::Gray);
        }

        ImGui::SetCursorScreenPos(ImVec2(p.x + gutter, p.y));
        const string before = card.traceCode;
        if (CodeField("##trace_code", card.traceCode, width - gutter, height / S(1.0f)))
            MoveBreakpoints(card, before);
        if (toggle >= 0) {
            const auto there = std::find_if(card.breakpoints.begin(), card.breakpoints.end(), [toggle](const TBreakpoint& point) { return point.line == toggle; });
            if (there != card.breakpoints.end())
                card.breakpoints.erase(there);
            else
                card.breakpoints.push_back(NewBreakpoint(toggle, lines[toggle]));
            SortBreakpoints(card);
        }
        ImGui::SetCursorScreenPos(p);
        ImGui::Dummy(ImVec2(width, height));
    }

    // True when "Remove" was pressed.
    bool BreakpointFields(TBreakpoint& point, const string& code, int visits, float width) {
        static const char* const Asks[] = { "Value of a variable", "Output of the line" };
        ImGui::PushID(point.id);

        const ImVec2 p = ImGui::GetCursorScreenPos();
        const ImVec2 removeSize = MeasureText("Remove", Font::Medium, 11.5f);
        const float removeW = removeSize.x + S(5.0f) + removeSize.y * 0.45f;
        const string title = "Line " + std::to_string(point.line + 1);
        const float titleW = MeasureText(title, Font::Bold, 12.0f).x;
        ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(p.x + S(6.0f), p.y + removeSize.y * 0.5f), S(5.0f), U32(Colors::Danger));
        DrawLabel(ImVec2(p.x + S(18.0f), p.y), title, 12.0f, Font::Bold, Colors::PrimaryDarkColor);
        DrawLabel(ImVec2(p.x + S(30.0f) + titleW, p.y), FitLabel(TrimText(code), Font::Code, 12.0f, width - titleW - removeW - S(50.0f)),
            12.0f, Font::Code, Colors::Gray);
        ImGui::SetCursorScreenPos(ImVec2(p.x + width - removeW, p.y));
        const bool remove = LinkButton("##remove", "Remove", Colors::Gray, 11.5f, true);
        ImGui::SetCursorScreenPos(p);
        ImGui::Dummy(ImVec2(width, removeSize.y + S(2.0f)));

        const float gap = S(10.0f), half = (width - gap) * 0.5f;
        int ask = point.output ? 1 : 0;
        if (Dropdown("##ask", ask, Asks, 2, point.output ? width : half))
            point.output = ask == 1;
        if (ask == 0) {
            ImGui::SameLine(0.0f, gap);
            TextField("##variable", point.variable, half, "Name of the variable, e.g. sum");
        }

        if (visits == 0)
            Hint("The program never gets to this line, so students are not asked.");
        if ((int)point.answers.size() < visits)
            point.answers.resize(visits);
        for (int i = 0; i < visits; i++) {
            ImGui::PushID(i);
            const string hint = string(point.output ? "Right output" : "Right value after this line") +
                (visits > 1 ? ", stop " + std::to_string(i + 1) + " of " + std::to_string(visits) : "");
            // Two next to each other when the line runs several times
            if (visits > 1 && i % 2 == 1)
                ImGui::SameLine(0.0f, gap);
            TextField("##answer", point.answers[i], visits > 1 ? half : width, hint.c_str());
            ImGui::PopID();
        }
        ImGui::PopID();
        return remove;
    }
}

void PredictDesignerScreen(TCard& card) {
    DesignerPageTitle("Predict the program");
    BeginScrollArea(DesignerFooterHeight());
    BeginPanel("##predict_panel");

    const float width = ImGui::GetContentRegionAvail().x;

    FieldLabel("Exercise title");
    TextField("##exercise_title", card.heading, width, "What will this program do?");
    Gap(10.0f);

    FieldLabel("Instructions \xC2\xB7 optional");
    TextField("##instructions", card.instructions, width, "Predict what happens at every red dot.");
    Gap(10.0f);

    // ---- Code -------------------------------------------------------------
    FieldLabel("Code");
    Hint("Any language works. Click next to a line number to set a breakpoint.");
    Gap(2.0f);
    CodeWithBreakpoints(card, width);
    Gap(10.0f);

    FieldLabel("Order of the lines \xC2\xB7 only needed for loops and ifs");
    TextField("##run_order", card.runOrder, width, "From top to bottom");
    vector<int> order;
    if (!TrimText(card.runOrder).empty() && !ReadRunOrder(card.runOrder, (int)CodeLines(card.traceCode).size(), order))
        UI::Text("This order does not fit the code, so the lines run from top to bottom. Write it like 1, 2-3 x3, 2, 5.",
            11.5f, Font::Medium, Colors::Danger, true);
    else
        Hint("The code is not really run, so write how it would go. 1, 2-3 x3, 2, 5 means: line 1, lines 2 and 3 three times, line 2, line 5.");
    Gap(12.0f);

    // ---- Breakpoints --------------------------------------------------------
    SectionLabel("BREAKPOINTS");
    Hint(card.breakpoints.empty() ? "None yet. Without one, students only read the code."
        : "The program stops after such a line and asks this.");
    Gap(6.0f);

    const vector<string> lines = CodeLines(card.traceCode);
    const vector<TraceStop> stops = TraceStops(card, TraceOrder(card));
    int removeIndex = -1;
    for (int i = 0; i < (int)card.breakpoints.size(); i++) {
        const int visits = (int)std::count_if(stops.begin(), stops.end(), [i](const TraceStop& stop) { return stop.breakpoint == i; });
        const int line = card.breakpoints[i].line;
        if (BreakpointFields(card.breakpoints[i], line < (int)lines.size() ? lines[line] : "", visits, width))
            removeIndex = i;
        Gap(12.0f);
    }
    if (removeIndex >= 0)
        card.breakpoints.erase(card.breakpoints.begin() + removeIndex);
    if (!stops.empty() && !IsTraceReady(card))
        Hint("Fill in every variable and answer. Until then, students can only read the code.");

    Gap(6.0f);
    CheckToggle("Students can retry this activity", card.allowRetry);

    EndPanel();
    EndScrollArea();

    DesignerFooter("Preview exercise");
}
