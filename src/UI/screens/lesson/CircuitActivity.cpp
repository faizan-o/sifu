/* CircuitActivity.cpp */

#include "CircuitActivity.h"
#include "../../components/student/StudentWidgets.h"

#include <algorithm>
#include <cmath>
#include <string>

using std::string;
using std::vector;
using namespace Student;

namespace {
    const float GateW = 66.0f, GateH = 42.0f;
    const float NodeW = 50.0f, NodeH = 28.0f;
    const float PaletteH = 52.0f, CanvasH = 296.0f;
    const float PortReach = 11.0f;                   // how far from a port the mouse can be
    const ImVec4 Red = ImVec4(0.74f, 0.29f, 0.22f, 1.0f);
    const ImVec4 RedSoft = ImVec4(0.98f, 0.91f, 0.89f, 1.0f);

    // Where a wire ends: both inputs of every gate, then the outputs of the card.
    const int FirstOutput = 1000;
    int& WireTo(Circuit& circuit, int end) {
        return end >= FirstOutput ? circuit.outputs[end - FirstOutput] : circuit.gates[end / 2].from[end % 2];
    }

    ImU32 U32(ImVec4 c) { return ImGui::ColorConvertFloat4ToU32(c); }

    ImVec4 SignalColor(int signal) { return signal == 1 ? Teal : signal == 0 ? ImVec4(0.55f, 0.60f, 0.60f, 1.0f) : ImVec4(0.78f, 0.79f, 0.76f, 1.0f); }

    // The usual symbols. (x, y) is the top left corner.
    void DrawGate(int type, float x, float y, ImVec4 fill, float border) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float left = x + 8.0f, right = x + GateW - 8.0f, middle = y + GateH * 0.5f, half = GateH * 0.5f;
        const ImU32 color = U32(fill), line = U32(Teal);
        const auto path = [&] {
            if (type == GateAnd) {
                dl->PathLineTo(At(left, y));
                for (int i = 0; i <= 16; i++) {
                    const float angle = -1.5708f + 3.14159f * i / 16.0f;
                    dl->PathLineTo(At(right - half + std::cos(angle) * half, middle + std::sin(angle) * half));
                }
                dl->PathLineTo(At(left, y + GateH));
            }
            else if (type == GateOr) {
                for (int i = 0; i <= 10; i++) {                       // top, to the tip
                    const float t = i / 10.0f;
                    dl->PathLineTo(At(left + (right - left) * t, y + half * t * t));
                }
                for (int i = 9; i >= 0; i--) {                        // bottom, back to the left
                    const float t = i / 10.0f;
                    dl->PathLineTo(At(left + (right - left) * t, y + GateH - half * t * t));
                }
                for (int i = 1; i < 8; i++) {                         // the curved back
                    const float angle = 3.14159f * i / 8.0f;
                    dl->PathLineTo(At(left + std::sin(angle) * 8.0f, y + GateH - GateH * i / 8.0f));
                }
            }
            else {
                dl->PathLineTo(At(left, y));
                dl->PathLineTo(At(right - 8.0f, middle));
                dl->PathLineTo(At(left, y + GateH));
            }
        };
        path();
        if (type == GateOr) dl->PathFillConcave(color);
        else                dl->PathFillConvex(color);
        path();
        dl->PathStroke(line, ImDrawFlags_Closed, UI::S(border));
        if (type == GateNot) {
            dl->AddCircleFilled(At(right - 4.0f, middle), UI::S(4.0f), color);
            dl->AddCircle(At(right - 4.0f, middle), UI::S(4.0f), line, 0, UI::S(border));
        }
        LabelCentered(GateNames[type], x + GateW * (type == GateNot ? 0.36f : 0.5f), middle, type == GateNot ? 8.0f : 10.0f, Ink, Font::Bold);
    }

    void DrawWire(ImVec2 from, ImVec2 to, int signal) {
        const ImVec2 a = At(from.x, from.y), b = At(to.x, to.y);
        const float bend = std::max(UI::S(24.0f), std::fabs(b.x - a.x) * 0.5f);
        ImGui::GetWindowDrawList()->AddBezierCubic(a, ImVec2(a.x + bend, a.y), ImVec2(b.x - bend, b.y), b,
            U32(SignalColor(signal)), UI::S(signal == 1 ? 3.0f : 2.2f));
    }

    void DrawPort(ImVec2 p, int signal, bool active) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddCircleFilled(At(p.x, p.y), UI::S(active ? 7.0f : 4.8f), U32(active ? Amber : SignalColor(signal)));
        dl->AddCircle(At(p.x, p.y), UI::S(active ? 7.0f : 4.8f), U32(White), 0, UI::S(1.2f));
    }

    void DrawNode(const string& name, int signal, float x, float y) {
        Box(x, y - NodeH * 0.5f, NodeW, NodeH, signal == 1 ? Teal : White, 7, true);
        const ImVec4 color = signal == 1 ? White : Ink;
        LabelCentered(name, x + 17.0f, y, 10.5f, color, Font::Bold, 26.0f);
        LabelCentered(signal < 0 ? "?" : std::to_string(signal), x + NodeW - 12.0f, y, 10.5f, signal == 1 ? White : Gray, Font::Medium);
    }

    void Table(const TCard& card, const CircuitRun& run, bool submitted, float x, float y, float w) {
        const int inputs = (int)card.circuitInputs.size(), outputs = (int)card.circuitOutputs.size();
        const float rowH = std::min(26.0f, (PaletteH + CanvasH - 30.0f) / (CircuitRows(card) + 1));
        const float mark = submitted ? 18.0f : 0.0f;
        const float column = (w - 20.0f - mark) / (inputs + outputs);
        Label("TRUTH TABLE", x, y + 6.0f, 8.0f, Teal, Font::Bold);
        y += 20.0f;
        Box(x, y, w, rowH * (CircuitRows(card) + 1) + 8.0f, Warm, 8, true);
        y += 4.0f;
        const auto middle = [&](int i) { return x + 10.0f + (i + 0.5f) * column; };
        for (int i = 0; i < inputs; i++)
            LabelCentered(InputName(card, i), middle(i), y + rowH * 0.5f, 9.5f, Ink, Font::Bold, column - 4.0f);
        for (int o = 0; o < outputs; o++)
            LabelCentered(OutputName(card, o), middle(inputs + o), y + rowH * 0.5f, 9.5f, Teal, Font::Bold, column - 4.0f);
        for (int row = 0; row < CircuitRows(card); row++) {
            y += rowH;
            const bool right = submitted && IsRowRight(card, run.circuit, row);
            if (submitted)
                Box(x + 4.0f, y + 1.0f, w - 8.0f, rowH - 2.0f, right ? Mint : RedSoft, 4);
            else if (row == run.row)
                Box(x + 4.0f, y + 1.0f, w - 8.0f, rowH - 2.0f, Cream, 4);
            for (int i = 0; i < inputs; i++)
                LabelCentered(std::to_string(InputValue(card, row, i)), middle(i), y + rowH * 0.5f, 9.5f, Gray);
            for (int o = 0; o < outputs; o++)
                LabelCentered(std::to_string(WantedValue(card, row, o)), middle(inputs + o), y + rowH * 0.5f, 9.5f, Ink, Font::Bold);
            if (submitted) {
                const ImVec2 icon = At(x + w - 17.0f, y + rowH * 0.5f);
                if (right) UI::DrawCheck(ImGui::GetWindowDrawList(), icon, UI::S(6.5f), U32(Teal));
                else       UI::DrawCross(ImGui::GetWindowDrawList(), icon, UI::S(5.0f), U32(Red));
            }
        }
        const float lineX = x + 10.0f + inputs * column;
        const float tableTop = y - CircuitRows(card) * rowH;
        ImGui::GetWindowDrawList()->AddLine(At(lineX, tableTop), At(lineX, y + rowH), U32(Colors::BorderColor), 1.0f);
    }

    // An invisible button in the middle of (x, y).
    bool Touch(int id, float x, float y, float w, float h) {
        ImGui::PushID(id);
        ImGui::SetCursorScreenPos(At(x - w * 0.5f, y - h * 0.5f));
        ImGui::InvisibleButton("##touch", ImVec2(w * CurrentPage().sx, h * CurrentPage().sy));
        ImGui::PopID();
        if (ImGui::IsItemHovered() || ImGui::IsItemActive())
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        return ImGui::IsItemActive() || ImGui::IsItemDeactivated();
    }
}

float CircuitActivity(const TCard& card, CircuitRun& run, bool submitted, float x, float y, float w) {
    Circuit& circuit = run.circuit;
    const int inputs = (int)card.circuitInputs.size(), outputs = (int)card.circuitOutputs.size();
    if ((int)circuit.outputs.size() != outputs) {
        circuit = Circuit();
        circuit.outputs.assign(outputs, NoWire);
        run.row = 0;
    }
    const bool editable = !submitted;
    const float tableW = std::max(132.0f, 20.0f + (inputs + outputs) * 32.0f + (submitted ? 18.0f : 0.0f));
    const float canvasW = w - tableW - 16.0f;
    Table(card, run, submitted, x + w - tableW, y, tableW);

    const Page& page = CurrentPage();
    const ImVec2 origin = At(0.0f, 0.0f), mousePx = ImGui::GetIO().MousePos;
    const ImVec2 mouse((mousePx.x - origin.x) / page.sx, (mousePx.y - origin.y) / page.sy);
    const float canvasY = y + PaletteH;
    const auto onCanvas = [&](ImVec2 p) { return p.x > x && p.x < x + canvasW && p.y > canvasY && p.y < canvasY + CanvasH; };
    const auto keepOnCanvas = [&](CircuitGate& gate) {
        gate.x = std::clamp(gate.x, NodeW + 20.0f, canvasW - NodeW - 20.0f - GateW);
        gate.y = std::clamp(gate.y, 6.0f, CanvasH - GateH - 6.0f);
    };

    // ---- Places of the ports --------------------------------------------------------------
    const auto inputY = [&](int i) { return canvasY + CanvasH * (i + 1) / (inputs + 1); };
    const auto outputY = [&](int i) { return canvasY + CanvasH * (i + 1) / (outputs + 1); };
    const auto sourceAt = [&](int source) {
        if (source < FirstGate)
            return ImVec2(x + 10.0f + NodeW + 7.0f, inputY(source));
        const CircuitGate& gate = circuit.gates[source - FirstGate];
        return ImVec2(x + gate.x + GateW - 3.0f, canvasY + gate.y + GateH * 0.5f);
    };
    const auto endAt = [&](int end) {
        if (end >= FirstOutput)
            return ImVec2(x + canvasW - 10.0f - NodeW - 7.0f, outputY(end - FirstOutput));
        const CircuitGate& gate = circuit.gates[end / 2];
        const float part = gate.type == GateNot ? 0.5f : end % 2 == 0 ? 0.25f : 0.75f;
        return ImVec2(x + gate.x + 5.0f, canvasY + gate.y + GateH * part);
    };
    const auto sources = [&] {
        vector<int> all;
        for (int i = 0; i < inputs; i++) all.push_back(i);
        for (int i = 0; i < (int)circuit.gates.size(); i++) all.push_back(FirstGate + i);
        return all;
    };
    const auto ends = [&] {
        vector<int> all;
        for (int i = 0; i < (int)circuit.gates.size(); i++) {
            all.push_back(i * 2);
            if (circuit.gates[i].type != GateNot) all.push_back(i * 2 + 1);
        }
        for (int i = 0; i < outputs; i++) all.push_back(FirstOutput + i);
        return all;
    };
    const auto allowed = [&](int source, int end) {
        return end >= FirstOutput || !DependsOn(circuit, source, end / 2);          // no circles
    };
    const auto nearest = [&](const vector<int>& places, const auto& at, const auto& fits) {
        int found = -1;
        float best = 20.0f;
        for (int place : places) {
            const ImVec2 p = at(place);
            const float distance = std::hypot(p.x - mouse.x, p.y - mouse.y);
            if (distance < best && fits(place)) {
                best = distance;
                found = place;
            }
        }
        return found;
    };

    // ---- Mouse ------------------------------------------------------------------------------
    // Ports come first, because they lie on top of the gates.
    static int loose = NoWire;         // the source of a wire that was pulled off its end
    static ImVec2 grab;                // where on the gate the mouse took it
    int wireFrom = NoWire;             // a wire is being pulled from this source ...
    int wireEnd = -1;                  // ... or from this end
    int newGate = -1, movedGate = -1;
    bool dropped = false;
    if (editable) {
        for (int source : sources()) {
            const ImVec2 p = sourceAt(source);
            if (Touch(source, p.x, p.y, PortReach * 2.0f, PortReach * 2.0f)) {
                wireFrom = source;
                dropped = ImGui::IsItemDeactivated();
            }
        }
        for (int end : ends()) {
            const ImVec2 p = endAt(end);
            const bool held = Touch(2000 + end, p.x, p.y, PortReach * 2.0f, PortReach * 1.7f);
            if (ImGui::IsItemActivated()) {
                loose = WireTo(circuit, end);
                WireTo(circuit, end) = NoWire;
            }
            if (held) {
                if (loose != NoWire) wireFrom = loose;
                else                 wireEnd = end;
                dropped = ImGui::IsItemDeactivated();
            }
        }
        for (int i = (int)circuit.gates.size() - 1; i >= 0; i--) {
            CircuitGate& gate = circuit.gates[i];
            const bool held = Touch(4000 + i, x + gate.x + GateW * 0.5f, canvasY + gate.y + GateH * 0.5f, GateW, GateH);
            if (ImGui::IsItemActivated())
                grab = ImVec2(mouse.x - gate.x, mouse.y - gate.y);
            if (held) {
                movedGate = i;
                dropped = ImGui::IsItemDeactivated();
            }
        }
        for (int i = 0; i < inputs; i++) {
            Touch(5000 + i, x + 10.0f + NodeW * 0.5f, inputY(i), NodeW, NodeH);
            if (ImGui::IsItemDeactivated() && ImGui::IsItemHovered())
                run.row ^= 1 << (inputs - 1 - i);
        }
        if ((int)circuit.gates.size() < MaxCircuitGates) {
            for (int type = 0; type < GateTypeCount; type++) {
                if (Touch(6000 + type, x + GateW * 0.5f + type * (GateW + 12.0f), y + GateH * 0.5f, GateW, GateH)) {
                    newGate = type;
                    dropped = ImGui::IsItemDeactivated();
                }
            }
        }
    }

    // What a pulled wire would connect to
    int target = -1;
    if (wireFrom != NoWire)
        target = nearest(ends(), endAt, [&](int end) { return allowed(wireFrom, end); });
    else if (wireEnd >= 0)
        target = nearest(sources(), sourceAt, [&](int source) { return allowed(source, wireEnd); });

    if (movedGate >= 0) {
        circuit.gates[movedGate].x = mouse.x - grab.x;
        circuit.gates[movedGate].y = mouse.y - grab.y;
    }
    if (dropped) {
        if (wireFrom != NoWire && target >= 0)
            WireTo(circuit, target) = wireFrom;
        else if (wireEnd >= 0 && target >= 0)
            WireTo(circuit, wireEnd) = target;
        else if (movedGate >= 0 && onCanvas(mouse))
            keepOnCanvas(circuit.gates[movedGate]);
        else if (movedGate >= 0)
            RemoveGate(circuit, movedGate);
        else if (newGate >= 0) {
            const ImVec2 moved = ImGui::GetMouseDragDelta(ImGuiMouseButton_Left, 0.0f);
            const bool clicked = std::fabs(moved.x) + std::fabs(moved.y) < UI::S(4.0f);
            if (clicked || onCanvas(mouse)) {
                CircuitGate gate;
                gate.type = newGate;
                const int count = (int)circuit.gates.size();
                gate.x = clicked ? canvasW * 0.5f - GateW + (count % 4) * 34.0f : mouse.x - x - GateW * 0.5f;
                gate.y = clicked ? 24.0f + (count % 5) * 50.0f : mouse.y - canvasY - GateH * 0.5f;
                keepOnCanvas(gate);
                circuit.gates.push_back(gate);
            }
        }
        wireFrom = NoWire;
        wireEnd = newGate = movedGate = target = -1;
    }

    // ---- Gates to take ----------------------------------------------------------------------
    for (int type = 0; type < GateTypeCount; type++)
        DrawGate(type, x + type * (GateW + 12.0f), y, editable ? Mint : Warm, 1.4f);
    const float hintX = x + GateTypeCount * (GateW + 12.0f) + 8.0f;
    Wrapped("Drag gates onto the board and pull wires between the dots. Click an input to switch it. Drag a gate off the board to remove it.",
        hintX, y + 2.0f, x + canvasW - hintX, 9.5f, Gray, nullptr, 3);

    // ---- Board --------------------------------------------------------------------------------
    ImDrawList* dl = ImGui::GetWindowDrawList();
    Box(x, canvasY, canvasW, CanvasH, Warm, 10, true);
    for (float dotY = 16.0f; dotY < CanvasH - 8.0f; dotY += 20.0f)
        for (float dotX = 16.0f; dotX < canvasW - 8.0f; dotX += 20.0f)
            dl->AddCircleFilled(At(x + dotX, canvasY + dotY), UI::S(0.9f), U32(UI::WithAlpha(Gray, 0.28f)), 6);

    vector<int> known(circuit.gates.size(), -2);
    const auto signal = [&](int source) { return SignalAt(card, circuit, source, run.row, known); };
    for (int end : ends())
        if (WireTo(circuit, end) != NoWire)
            DrawWire(sourceAt(WireTo(circuit, end)), endAt(end), signal(WireTo(circuit, end)));
    for (int i = 0; i < inputs; i++)
        DrawNode(InputName(card, i), InputValue(card, run.row, i), x + 10.0f, inputY(i));
    for (int i = 0; i < outputs; i++)
        DrawNode(OutputName(card, i), signal(circuit.outputs[i]), x + canvasW - 10.0f - NodeW, outputY(i));
    for (int i = 0; i < (int)circuit.gates.size(); i++)
        DrawGate(circuit.gates[i].type, x + circuit.gates[i].x, canvasY + circuit.gates[i].y,
            i == movedGate ? onCanvas(mouse) ? Cream : RedSoft : White, i == movedGate ? 2.0f : 1.4f);
    for (int source : sources())
        DrawPort(sourceAt(source), signal(source), wireEnd >= 0 && source == target);
    for (int end : ends())
        DrawPort(endAt(end), signal(WireTo(circuit, end)), wireFrom != NoWire && end == target);

    // What is held with the mouse
    if (wireFrom != NoWire)
        DrawWire(sourceAt(wireFrom), target >= 0 ? endAt(target) : mouse, signal(wireFrom));
    else if (wireEnd >= 0)
        DrawWire(target >= 0 ? sourceAt(target) : mouse, endAt(wireEnd), target >= 0 ? signal(target) : -1);
    else if (newGate >= 0)
        DrawGate(newGate, mouse.x - GateW * 0.5f, mouse.y - GateH * 0.5f, Cream, 2.0f);
    return canvasY + CanvasH + 14.0f;
}
