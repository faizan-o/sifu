/* CodeBlanks.h
 *
 * The code of a "fill in the blanks" card. Two or more underscores in a row are
 * one blank:  int __ = 10;
 */
#pragma once

#include <string>
#include <vector>

// A part of one line: a blank, a run of spaces, or anything between those.
struct CodePiece {
    std::string text;
    int blank = -1;        // number of the blank from the top, -1 = text
};

inline std::vector<std::vector<CodePiece>> SplitCode(const std::string& code) {
    std::vector<std::vector<CodePiece>> lines(1);
    int blanks = 0;
    size_t i = 0;
    while (i < code.size()) {
        std::vector<CodePiece>& line = lines.back();
        if (code[i] == '\n') {
            lines.emplace_back();
            i++;
        }
        else if (code.compare(i, 2, "__") == 0) {
            while (i < code.size() && code[i] == '_')
                i++;
            line.push_back({ "", blanks++ });
        }
        else {
            const bool space = code[i] == ' ' || code[i] == '\t';
            std::string text;
            while (i < code.size() && code[i] != '\n' && code.compare(i, 2, "__") != 0 &&
                (code[i] == ' ' || code[i] == '\t') == space) {
                if (code[i] == '\t') text += "    ";
                else                 text += code[i];
                i++;
            }
            line.push_back({ text, -1 });
        }
    }
    return lines;
}

inline int CountBlanks(const std::string& code) {
    int count = 0;
    for (const std::vector<CodePiece>& line : SplitCode(code))
        for (const CodePiece& piece : line)
            count += piece.blank >= 0;
    return count;
}
