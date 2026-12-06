/* CourseParser.cpp */

#include "CourseParser.h"
#include "CourseInterpreter.h"

#include <filesystem>
#include <fstream>
#include <iterator>

using std::string;
using std::vector;

CourseParseResult ParseCourseText(const string& source, const string& baseDir) {
    CourseParseResult result;

    const vector<Token> tokens = TokenizeCourse(source, result.errors);

    // Syntax errors first: every one is reported, but the structure isn't checked.
    if (!result.errors.empty())
        return result;

    result.ok = InterpretCourse(tokens, baseDir, result.course, result.errors, result.warnings);

    if (!result.ok)
        result.course = TCourse();

    return result;
}

CourseParseResult LoadCourseFile(const string& filePath) {
    std::ifstream file(std::filesystem::u8path(filePath), std::ios::binary);
    if (!file) {
        CourseParseResult result;
        result.errors.push_back({ 0, "could not open " + filePath });
        return result;
    }

    const string source((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

    string baseDir = std::filesystem::u8path(filePath).parent_path().u8string();
    if (baseDir.empty())
        baseDir = ".";

    return ParseCourseText(source, baseDir);
}

string FormatParseMessage(const ParseMessage& message) {
    if (message.line <= 0)
        return message.text;
    return "line " + std::to_string(message.line) + ": " + message.text;
}
