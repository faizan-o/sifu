/* TimeBomb.h
 *
 * A "time bomb" card: several quick questions that share one countdown.
 */
#pragma once

#include <string>
#include <vector>

#include "types.h"

inline constexpr int MaxBombQuestions = 10;
inline constexpr int MinBombSeconds = 5;
inline constexpr int MaxBombSeconds = 600;

// "int, float , string" -> int | float | string. Empty parts are left out.
inline std::vector<std::string> SplitOptions(const std::string& text) {
    std::vector<std::string> options;
    size_t start = 0;
    while (start <= text.size()) {
        size_t end = text.find(',', start);
        if (end == std::string::npos)
            end = text.size();
        const std::string part = text.substr(start, end - start);
        const size_t first = part.find_first_not_of(" \t");
        if (first != std::string::npos)
            options.push_back(part.substr(first, part.find_last_not_of(" \t") - first + 1));
        start = end + 1;
    }
    return options;
}

// Students only get questions with a text and something to choose from.
inline bool IsBombQuestionReady(const TBombQuestion& question) {
    return question.text.find_first_not_of(" \t") != std::string::npos && SplitOptions(question.options).size() >= 2;
}
