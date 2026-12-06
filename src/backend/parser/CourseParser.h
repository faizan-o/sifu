/* CourseParser.h
 *
 * Reads a Fractal course file (see docs/course-file-format.md):
 *
 *   CourseParseResult result = LoadCourseFile("courses/programming.fractal");
 *   if (!result.ok)
 *       for (const ParseMessage& e : result.errors)
 *           std::cerr << FormatParseMessage(e) << "\n";
 *
 * Text  --TokenizeCourse-->  tokens  --InterpretCourse-->  TCourse
 */
#pragma once

#include <string>
#include <vector>

#include "CourseTokenizer.h"
#include "../../types/types.h"

struct CourseParseResult {
    bool ok = false;                      // true when there are no errors
    TCourse course;                       // filled in when ok
    std::vector<ParseMessage> errors;     // the file was rejected
    std::vector<ParseMessage> warnings;   // the file loaded, but something was fixed or skipped
};

// Parses course text already in memory. `baseDir` is the folder relative
// #RegisterAsset paths are resolved against ("" leaves them as written and
// skips the file-exists check).
CourseParseResult ParseCourseText(const std::string& source, const std::string& baseDir = "");

// Reads and parses a course file from disk. Assets resolve against its folder.
CourseParseResult LoadCourseFile(const std::string& filePath);

// "line 12: Deck \"Intro\" is missing deck_id"
std::string FormatParseMessage(const ParseMessage& message);
