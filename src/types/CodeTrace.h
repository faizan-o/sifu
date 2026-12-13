/* CodeTrace.h
 *
 * A "predict the program" card: code that runs line by line and stops at its
 * breakpoints to ask for a value or for the output.
 *
 * The code is not really run, so it can be in any language. The lines go from top
 * to bottom, or in the order the teacher wrote: "1, 2-3 x3, 2, 5". Lines count from
 * 0 here and from 1 on the screen and in the file.
 */
#pragma once

#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>

#include "types.h"

inline constexpr int MaxBreakpoints = 10;
inline constexpr int MaxTraceSteps = 300;

inline std::string TrimText(const std::string& s) {
    const size_t begin = s.find_first_not_of(" \t\r\n");
    return begin == std::string::npos ? "" : s.substr(begin, s.find_last_not_of(" \t\r\n") - begin + 1);
}

// The lines of the code, with spaces instead of tabs.
inline std::vector<std::string> CodeLines(const std::string& code) {
    std::vector<std::string> lines(1);
    for (char c : code) {
        if (c == '\n')      lines.emplace_back();
        else if (c == '\t') lines.back() += "    ";
        else if (c != '\r') lines.back() += c;
    }
    return lines;
}

// Not empty lines, brackets, comments, #include or using.
inline bool IsRunnableLine(const std::string& line) {
    const std::string text = TrimText(line);
    return text.find_first_not_of("{}(); ") != std::string::npos && text[0] != '#' &&
        text.compare(0, 2, "//") != 0 && text.compare(0, 6, "using ") != 0;
}

// Reads "1, 2-3 x3, 5". False when it does not fit the code.
inline bool ReadRunOrder(const std::string& text, int lineCount, std::vector<int>& order) {
    order.clear();
    size_t i = 0;
    const auto spaces = [&] { while (i < text.size() && (text[i] == ' ' || text[i] == '\t')) i++; };
    const auto number = [&](int& out) {
        spaces();
        const size_t start = i;
        out = 0;
        while (i < text.size() && text[i] >= '0' && text[i] <= '9' && i - start < 4)
            out = out * 10 + (text[i++] - '0');
        spaces();
        return i > start;
    };
    while (true) {
        int first, last, times = 1;
        if (!number(first))
            return false;
        last = first;
        if (i < text.size() && text[i] == '-' && (i++, !number(last)))
            return false;
        if (i < text.size() && (text[i] == 'x' || text[i] == 'X') && (i++, !number(times)))
            return false;
        if (first < 1 || last < first || last > lineCount || times < 1)
            return false;
        if ((last - first + 1) * times + (int)order.size() > MaxTraceSteps)
            return false;
        for (int n = 0; n < times; n++)
            for (int line = first; line <= last; line++)
                order.push_back(line - 1);
        if (i == text.size())
            return true;
        if (text[i++] != ',')
            return false;
    }
}

// The lines in the order they are highlighted.
inline std::vector<int> TraceOrder(const TCard& card) {
    const std::vector<std::string> lines = CodeLines(card.traceCode);
    std::vector<int> order;
    if (!TrimText(card.runOrder).empty() && ReadRunOrder(card.runOrder, (int)lines.size(), order))
        return order;
    order.clear();
    for (int i = 0; i < (int)lines.size() && (int)order.size() < MaxTraceSteps; i++)
        if (IsRunnableLine(lines[i]))
            order.push_back(i);
    return order;
}

struct TraceStop {
    int step = 0;              // index into the order
    int breakpoint = 0;        // index into card.breakpoints
    int visit = 0;             // how often it stopped there before
};

inline std::vector<TraceStop> TraceStops(const TCard& card, const std::vector<int>& order) {
    std::vector<TraceStop> stops;
    std::vector<int> visits(card.breakpoints.size(), 0);
    for (int step = 0; step < (int)order.size(); step++)
        for (int b = 0; b < (int)card.breakpoints.size(); b++)
            if (card.breakpoints[b].line == order[step])
                stops.push_back({ step, b, visits[b]++ });
    return stops;
}

inline std::string ExpectedAt(const TCard& card, const TraceStop& stop) {
    const std::vector<std::string>& answers = card.breakpoints[stop.breakpoint].answers;
    return stop.visit < (int)answers.size() ? TrimText(answers[stop.visit]) : "";
}

// Everything students are asked has an answer.
inline bool IsTraceReady(const TCard& card) {
    const std::vector<TraceStop> stops = TraceStops(card, TraceOrder(card));
    return !stops.empty() && std::all_of(stops.begin(), stops.end(), [&](const TraceStop& stop) {
        const TBreakpoint& point = card.breakpoints[stop.breakpoint];
        return !ExpectedAt(card, stop).empty() && (point.output || !TrimText(point.variable).empty());
    });
}

// Extra spaces do not matter. For values, neither do quotes, and 5.0 is 5.
inline bool IsSameAnswer(const std::string& given, const std::string& expected, bool output) {
    const auto tidy = [output](const std::string& s) {
        std::string out;
        for (char c : TrimText(s)) {
            const bool space = c == ' ' || c == '\t';
            if (!space || out.back() != ' ')
                out += space ? ' ' : c;
        }
        if (!output && out.size() >= 2 && (out[0] == '"' || out[0] == '\'') && out.back() == out[0])
            out = out.substr(1, out.size() - 2);
        return out;
    };
    const std::string a = tidy(given), b = tidy(expected);
    if (a == b)
        return true;
    if (output || a.empty() || b.empty())
        return false;
    char *endA, *endB;
    const double x = std::strtod(a.c_str(), &endA), y = std::strtod(b.c_str(), &endB);
    return *endA == '\0' && *endB == '\0' && x == y;
}
