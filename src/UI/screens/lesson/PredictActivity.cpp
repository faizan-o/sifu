/* PredictActivity.cpp */

#include "PredictActivity.h"
#include "../../../types/CodeTrace.h"
#include "../../components/student/StudentWidgets.h"

#include <algorithm>

using std::string;
using std::vector;
using namespace Student;

namespace {
    const float StepSeconds = 0.7f;
    const float LineH = 25.0f;
    const float PanelW = 262.0f;
    const ImVec4 Red = ImVec4(0.74f, 0.29f, 0.22f, 1.0f);
    const ImVec4 RedSoft = ImVec4(0.98f, 0.91f, 0.89f, 1.0f);

    ImU32 U32(ImVec4 c) { return ImGui::ColorConvertFloat4ToU32(c); }

    // The question the highlight is waiting at, -1 = none.
    int WaitingStop(const TraceRun& run, const vector<TraceStop>& stops) {
        const int next = (int)run.answers.size();
        return run.started && next < (int)stops.size() && stops[next].step == run.step ? next : -1;
    }

    string LineName(const TBreakpoint& point) { return "Line " + std::to_string(point.line + 1); }

    // One answered stop: "Line 3 · sum = 6"
    float AnsweredStop(const TCard& card, const TraceStop& stop, const string& given, bool reveal, float x, float y, float w) {
        const TBreakpoint& point = card.breakpoints[stop.breakpoint];
        const string expected = ExpectedAt(card, stop);
        const bool right = IsSameAnswer(given, expected, point.output);
        const string before = point.output ? "prints " : TrimText(point.variable) + " = ";
        string text = before + given;
        if (!right && reveal)
            text += "\nRight: " + before + expected;

        const float textW = w - 44.0f;
        const float h = 28.0f + WrappedHeight(text, textW, 11.0f, Font::Code);
        Box(x, y, w, h, right ? Mint : RedSoft, 7);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 icon = At(x + 17.0f, y + h * 0.5f);
        if (right) UI::DrawCheck(dl, icon, UI::S(8.0f), U32(Teal));
        else       UI::DrawCross(dl, icon, UI::S(6.5f), U32(Red));
        Label(LineName(point), x + 34.0f, y + 13.0f, 8.5f, Gray, Font::Medium);
        Wrapped(text, x + 34.0f, y + 21.0f, textW, 11.0f, Ink, Font::Code);
        return y + h + 7.0f;
    }

    // Scrolls the card when the highlighted line is outside of it.
    void ShowLine(float y) {
        const float top = ImGui::GetWindowPos().y, height = ImGui::GetWindowHeight();
        const float line = At(0.0f, y).y;
        if (line < top + UI::S(20.0f) || line + UI::S(LineH) > top + height - UI::S(20.0f))
            ImGui::SetScrollY(std::clamp(ImGui::GetScrollY() + line - top - height * 0.4f, 0.0f, ImGui::GetScrollMaxY()));
    }
}

bool IsTraceWaiting(const TCard& card, const TraceRun& run) {
    return WaitingStop(run, TraceStops(card, TraceOrder(card))) >= 0;
}

bool IsTraceOver(const TCard& card, const TraceRun& run) {
    return run.started && run.step >= (int)TraceOrder(card).size();
}

void AnswerTrace(const TCard& card, TraceRun& run) {
    const string given = TrimText(run.input);
    if (given.empty() || !IsTraceWaiting(card, run))
        return;
    run.answers.push_back(given);
    run.input.clear();
    run.step++;
    run.time = 0.0f;
}

int TraceStopCount(const TCard& card) { return (int)TraceStops(card, TraceOrder(card)).size(); }

int TraceScore(const TCard& card, const TraceRun& run) {
    const vector<TraceStop> stops = TraceStops(card, TraceOrder(card));
    int right = 0;
    for (size_t i = 0; i < run.answers.size() && i < stops.size(); i++)
        right += IsSameAnswer(run.answers[i], ExpectedAt(card, stops[i]), card.breakpoints[stops[i].breakpoint].output);
    return right;
}

float PredictActivity(const TCard& card, TraceRun& run, bool submitted, bool reveal, float x, float y, float w) {
    const vector<string> lines = CodeLines(card.traceCode);
    const vector<int> order = TraceOrder(card);
    const vector<TraceStop> stops = TraceStops(card, order);
    const Page& page = CurrentPage();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    // ---- Next line ------------------------------------------------------------------
    const int steps = (int)order.size();
    int waiting = submitted ? -1 : WaitingStop(run, stops);
    if (run.started && !submitted && waiting < 0 && run.step < steps) {
        run.time += ImGui::GetIO().DeltaTime;
        if (run.time >= StepSeconds) {
            run.time = 0.0f;
            run.step++;
            waiting = WaitingStop(run, stops);
        }
    }
    const int current = run.started && !submitted && run.step < steps ? order[run.step] : -1;

    // ---- Code --------------------------------------------------------------------------
    const bool asks = IsTraceReady(card);
    const float codeW = asks ? w - PanelW - 16.0f : w;
    const float codeH = std::max(lines.size() * LineH + 24.0f, asks ? 220.0f : 0.0f);
    Box(x, y, codeW, codeH, Warm, 10, true);
    for (int i = 0; i < (int)lines.size(); i++) {
        const float lineY = y + 12.0f + i * LineH, middle = lineY + LineH * 0.5f;
        if (i == current) {
            Box(x + 1.0f, lineY, codeW - 2.0f, LineH, Cream, 0);
            Box(x + 1.0f, lineY, 4.0f, LineH, Amber, 0);
        }
        const bool stopsHere = std::any_of(card.breakpoints.begin(), card.breakpoints.end(), [i](const TBreakpoint& p) { return p.line == i; });
        if (stopsHere)
            dl->AddCircleFilled(At(x + 18.0f, middle), UI::S(5.0f), U32(Red));
        LabelRight(std::to_string(i + 1), x + 48.0f, middle, 10.0f, i == current ? Ink : Gray, Font::Code);
        if (!lines[i].empty())
            Label(lines[i], x + 60.0f, middle, 12.0f, Ink, Font::Code, codeW - 72.0f);
    }
    if (!asks)
        return y + codeH + 14.0f;

    static const TraceRun* shownRun = nullptr;
    static int shownStep = -1;
    if (current >= 0 && (shownRun != &run || shownStep != run.step))
        ShowLine(y + 12.0f + current * LineH);
    shownRun = &run;
    shownStep = run.step;

    // ---- Question, next to the code. It stays in view when long code scrolls. -------------
    const float panelX = x + w - PanelW;
    const float scrolled = ImGui::GetScrollY() / page.sy + 14.0f;
    float panelY = submitted ? y : std::max(y, std::min(scrolled, y + codeH - 170.0f));
    if (waiting >= 0) {
        const TraceStop& stop = stops[waiting];
        const TBreakpoint& point = card.breakpoints[stop.breakpoint];
        const string question = point.output ? "What does this line print?" : "What is the value of " + TrimText(point.variable) + " after this line?";
        const float questionH = WrappedHeight(question, PanelW - 28.0f, 13.5f, Font::Bold);
        const float h = questionH + 112.0f;
        Box(panelX, panelY, PanelW, h, Cream, 10);
        dl->AddCircleFilled(At(panelX + 19.0f, panelY + 19.0f), UI::S(4.5f), U32(Red));
        Label("Stopped at line " + std::to_string(point.line + 1), panelX + 30.0f, panelY + 19.0f, 9.5f, Gray, Font::Medium);
        LabelRight(std::to_string(waiting + 1) + " of " + std::to_string(stops.size()), panelX + PanelW - 14.0f, panelY + 19.0f, 9.0f, Gray);
        Wrapped(question, panelX + 14.0f, panelY + 34.0f, PanelW - 28.0f, 13.5f, Ink, Font::Bold);

        ImGui::PushID(waiting);
        ImGui::SetCursorScreenPos(At(panelX + 14.0f, panelY + 42.0f + questionH));
        static const TraceRun* focusedRun = nullptr;
        static int focusedStop = -1;
        if (focusedRun != &run || focusedStop != waiting)
            ImGui::SetKeyboardFocusHere();
        focusedRun = &run;
        focusedStop = waiting;
        UI::TextField("##answer", run.input, (PanelW - 28.0f) * page.sx, point.output ? "Type the output" : "Type the value");
        ImGui::PopID();
        Label("Press Enter to go on.", panelX + 14.0f, panelY + h - 14.0f, 9.0f, Gray);
        if (ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false))
            AnswerTrace(card, run);
        panelY += h + 12.0f;
    }
    else if (!submitted) {
        const string text = run.started ? current >= 0 ? "Running line " + std::to_string(current + 1) + "..." : "The program has ended."
            : "The program runs line by line and stops at every red dot. Predict what happens there.";
        const float h = WrappedHeight(text, PanelW - 28.0f, 11.5f) + 26.0f;
        Box(panelX, panelY, PanelW, h, Warm, 10);
        Wrapped(text, panelX + 14.0f, panelY + 13.0f, PanelW - 28.0f, 11.5f, run.started ? Ink : Gray);
        panelY += h + 12.0f;
    }

    // ---- Answers so far, the newest first while the program runs ----------------------------
    const int answered = (int)std::min(run.answers.size(), stops.size());
    if (answered > 0) {
        Label("YOUR PREDICTIONS", panelX, panelY + 5.0f, 8.0f, Teal, Font::Bold);
        panelY += 16.0f;
        for (int n = 0; n < answered; n++) {
            const int i = submitted ? n : answered - 1 - n;
            panelY = AnsweredStop(card, stops[i], run.answers[i], reveal, panelX, panelY, PanelW);
        }
    }
    return std::max(y + codeH, panelY) + 14.0f;
}
