/* CourseInterpreter.h
 *
 * Second stage of reading a Fractal course file: walks the tokens with a stack
 * of open blocks (Course > Module > Deck > Card) and builds a TCourse.
 *
 * Errors make the file unusable (bad nesting, missing ids or counts, wrong
 * counts, duplicate ids). Warnings are problems the interpreter fixed or
 * skipped (bad value -> default, unknown card type -> card skipped, ...).
 */
#pragma once

#include <string>
#include <vector>

#include "CourseTokenizer.h"
#include "../../types/types.h"

// The newest format version this code can read.
constexpr int FractalFormatVersion = 1;

// `baseDir` is the folder of the course file; relative #RegisterAsset paths
// are resolved against it and checked to exist. Pass "" to skip that check.
// Returns true when there were no errors.
bool InterpretCourse(
    const std::vector<Token>& tokens,
    const std::string& baseDir,
    TCourse& course,
    std::vector<ParseMessage>& errors,
    std::vector<ParseMessage>& warnings);
