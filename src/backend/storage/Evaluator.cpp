/* Evaluator.cpp */

#include "Evaluator.h"
#include "DeckFolders.h"
#include "../parser/CourseTokenizer.h"
#include "../writer/CourseWriter.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

using std::string;
using std::vector;
namespace fs = std::filesystem;

namespace {
    const char* const EmptyFile =
        "Fractal 1\n"
        "// Courses currently being taken, last opened at the bottom.\n"
        "\n"
        "#Begin Evaluator \"Courses in progress\"\n"
        "#End Evaluator\n";

    bool g_Loaded = false;
    vector<string> g_Ids;

    string EvaluatorPath() {
        return (fs::u8path(StudyFolder()) / EvaluatorFileName).u8string();
    }

    struct EvaluatorFile {
        vector<string> lines;        // without line endings
        vector<string> ids;
        vector<int> idLines;         // line number (from 0) of each id
        int endLine = -1;            // line number of "#End Evaluator"
    };

    bool Read(EvaluatorFile& out, string& error) {
        if (!EnsureEvaluatorFile(error))
            return false;

        std::ifstream file(fs::u8path(EvaluatorPath()), std::ios::binary);
        const string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

        vector<ParseMessage> errors;
        const vector<Token> tokens = TokenizeCourse(text, errors);
        if (!errors.empty()) {
            error = string(EvaluatorFileName) + ", line " + std::to_string(errors.front().line) + ": " + errors.front().text;
            return false;
        }

        for (const Token& token : tokens) {
            if (token.type == TokenType::Property && token.text == "course_id") {
                out.ids.push_back(token.value);
                out.idLines.push_back(token.line - 1);
            }
            else if (token.type == TokenType::End && token.kind == "Evaluator") {
                out.endLine = token.line - 1;
            }
        }
        if (out.endLine < 0) {
            error = string(EvaluatorFileName) + " has no '#End Evaluator' line";
            return false;
        }

        for (size_t start = 0; start < text.size(); ) {
            const size_t end = std::min(text.find('\n', start), text.size());
            string line = text.substr(start, end - start);
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            out.lines.push_back(line);
            start = end + 1;
        }
        return true;
    }

    // The tokenizer turns \\n and \\\\ in a value back into the real characters.
    string Escape(const string& value) {
        string out;
        for (char c : value) {
            if (c == '\n')      out += "\\n";
            else if (c == '\\') out += "\\\\";
            else                out += c;
        }
        return out;
    }

    // Takes `courseId` out of the file, then adds it back at the end if `add`.
    bool Rewrite(const string& courseId, bool add, string& error) {
        EvaluatorFile file;
        if (!Read(file, error))
            return false;

        string text;
        for (int i = 0; i < (int)file.lines.size(); i++) {
            bool skip = false;
            for (size_t k = 0; k < file.ids.size(); k++)
                skip = skip || (file.idLines[k] == i && file.ids[k] == courseId);
            if (skip)
                continue;
            if (add && i == file.endLine)
                text += "course_id = " + Escape(courseId) + "\n";
            text += file.lines[i] + "\n";
        }

        if (!WriteFileSafely(EvaluatorPath(), text, error))
            return false;
        g_Loaded = false;
        return true;
    }
}

bool EnsureEvaluatorFile(string& error) {
    const string path = EvaluatorPath();
    std::error_code ec;
    if (fs::exists(fs::u8path(path), ec))
        return true;
    return WriteFileSafely(path, EmptyFile, error);
}

const vector<string>& CoursesInProgress() {
    if (!g_Loaded) {
        g_Loaded = true;
        EvaluatorFile file;
        string error;
        if (!Read(file, error))
            std::cerr << "[decks] " << error << "\n";
        g_Ids = file.ids;
    }
    return g_Ids;
}

bool IsInProgress(const string& courseId) {
    const vector<string>& ids = CoursesInProgress();
    return std::find(ids.begin(), ids.end(), courseId) != ids.end();
}

bool StartCourse(const string& courseId, string& error) { return Rewrite(courseId, true, error); }
bool StopCourse(const string& courseId, string& error)  { return Rewrite(courseId, false, error); }
