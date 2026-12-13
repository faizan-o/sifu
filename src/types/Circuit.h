/* Circuit.h
 *
 * A "build the circuit" card: the teacher gives the truth table, the student
 * connects AND, OR and NOT gates until the circuit does the same.
 *
 * Row 0 of the table has every input at 0, the last row has every input at 1. The
 * first input changes slowest, as in any truth table.
 */
#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "types.h"

inline constexpr int MaxCircuitInputs = 4;
inline constexpr int MaxCircuitOutputs = 3;
inline constexpr int MaxCircuitGates = 30;

enum GateType { GateAnd, GateOr, GateNot, GateTypeCount };
inline const char* const GateNames[GateTypeCount] = { "AND", "OR", "NOT" };

// Where a wire comes from: an input (0, 1, ...) or a gate (FirstGate + its index).
inline constexpr int NoWire = -1;
inline constexpr int FirstGate = 100;

struct CircuitGate {
    int type = GateAnd;
    float x = 0.0f, y = 0.0f;              // on the student's canvas
    int from[2] = { NoWire, NoWire };      // NOT only uses the first
};

struct Circuit {
    std::vector<CircuitGate> gates;
    std::vector<int> outputs;              // where the wire of every output comes from
};

inline int CircuitRows(const TCard& card) { return 1 << card.circuitInputs.size(); }
inline int InputValue(const TCard& card, int row, int input) { return (row >> ((int)card.circuitInputs.size() - 1 - input)) & 1; }
inline int WantedValue(const TCard& card, int row, int output) { return card.circuitOutputs[output].values[row] == '1'; }

// "A", "B" ... and "Q", "R" ... for names that were left empty
inline std::string InputName(const TCard& card, int i) {
    return card.circuitInputs[i].empty() ? std::string(1, (char)('A' + i)) : card.circuitInputs[i];
}
inline std::string OutputName(const TCard& card, int i) {
    return card.circuitOutputs[i].name.empty() ? std::string(1, (char)('Q' + i)) : card.circuitOutputs[i].name;
}

// Adds or removes inputs at the end. What the table says about the others is kept.
inline void SetInputCount(TCard& card, int count) {
    count = std::clamp(count, 1, MaxCircuitInputs);
    while ((int)card.circuitInputs.size() != count) {
        const bool add = (int)card.circuitInputs.size() < count;
        if (add) card.circuitInputs.push_back("");
        else     card.circuitInputs.pop_back();
        for (TCircuitOutput& output : card.circuitOutputs) {
            std::string values;
            for (int row = 0; row < CircuitRows(card); row++)
                values += output.values[add ? row >> 1 : row << 1];
            output.values = values;
        }
    }
}

inline void SetOutputCount(TCard& card, int count) {
    count = std::clamp(count, 1, MaxCircuitOutputs);
    while ((int)card.circuitOutputs.size() < count)
        card.circuitOutputs.push_back({ "", std::string(CircuitRows(card), '0') });
    card.circuitOutputs.resize(count);
}

// The signal at a source: 0, 1, or -1 when a wire is missing. `known` remembers the
// gates that were already worked out; start with one -2 for every gate.
inline int SignalAt(const TCard& card, const Circuit& circuit, int source, int row, std::vector<int>& known) {
    if (source == NoWire)
        return -1;
    if (source < FirstGate)
        return source < (int)card.circuitInputs.size() ? InputValue(card, row, source) : -1;
    const int index = source - FirstGate;
    if (index >= (int)circuit.gates.size())
        return -1;
    if (known[index] != -2)
        return known[index];
    known[index] = -1;                     // also ends a circle, should there ever be one
    const CircuitGate& gate = circuit.gates[index];
    const int a = SignalAt(card, circuit, gate.from[0], row, known);
    const int b = gate.type == GateNot ? 0 : SignalAt(card, circuit, gate.from[1], row, known);
    if (a >= 0 && b >= 0)
        known[index] = gate.type == GateAnd ? a & b : gate.type == GateOr ? a | b : 1 - a;
    return known[index];
}

inline int OutputAt(const TCard& card, const Circuit& circuit, int output, int row) {
    std::vector<int> known(circuit.gates.size(), -2);
    return output < (int)circuit.outputs.size() ? SignalAt(card, circuit, circuit.outputs[output], row, known) : -1;
}

// Every output gets a signal.
inline bool IsCircuitConnected(const TCard& card, const Circuit& circuit) {
    for (int i = 0; i < (int)card.circuitOutputs.size(); i++)
        if (OutputAt(card, circuit, i, 0) < 0)
            return false;
    return true;
}

inline bool IsRowRight(const TCard& card, const Circuit& circuit, int row) {
    for (int i = 0; i < (int)card.circuitOutputs.size(); i++)
        if (OutputAt(card, circuit, i, row) != WantedValue(card, row, i))
            return false;
    return true;
}

inline int RightRows(const TCard& card, const Circuit& circuit) {
    int right = 0;
    for (int row = 0; row < CircuitRows(card); row++)
        right += IsRowRight(card, circuit, row);
    return right;
}

// True when `source` already depends on the gate, so a wire from it would make a circle.
inline bool DependsOn(const Circuit& circuit, int source, int gate) {
    std::vector<int> open{ source };
    std::vector<bool> seen(circuit.gates.size(), false);
    while (!open.empty()) {
        const int index = open.back() - FirstGate;
        open.pop_back();
        if (index < 0 || index >= (int)circuit.gates.size() || seen[index])
            continue;
        if (index == gate)
            return true;
        seen[index] = true;
        open.push_back(circuit.gates[index].from[0]);
        open.push_back(circuit.gates[index].from[1]);
    }
    return false;
}

// Also removes its wires.
inline void RemoveGate(Circuit& circuit, int gate) {
    circuit.gates.erase(circuit.gates.begin() + gate);
    const auto fix = [gate](int& from) {
        if (from == FirstGate + gate)     from = NoWire;
        else if (from > FirstGate + gate) from--;
    };
    for (CircuitGate& other : circuit.gates) {
        fix(other.from[0]);
        fix(other.from[1]);
    }
    for (int& from : circuit.outputs)
        fix(from);
}
