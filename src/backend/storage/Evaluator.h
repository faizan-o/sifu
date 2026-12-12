/* Evaluator.h
 *
 * decks/study/evaluator.fractal remembers which courses are being taken:
 *
 *   Fractal 1
 *   // Courses currently being taken, last opened at the bottom.
 *   #Begin Evaluator "Courses in progress"
 *   course_id = 5b0e7c9a2f41d863
 *   #End Evaluator
 *
 * Only the course_id lines are changed here. Every other line is kept as it is,
 * so the evaluation rules can be added to this file later.
 */
#pragma once

#include <string>
#include <vector>

// Writes an empty evaluator.fractal if there is none.
bool EnsureEvaluatorFile(std::string& error);

// Course ids in the file, last opened at the end. An id stays listed even if
// its course file is missing.
const std::vector<std::string>& CoursesInProgress();
bool IsInProgress(const std::string& courseId);

// Adds the course, or moves it to the end if it is already there.
bool StartCourse(const std::string& courseId, std::string& error);
bool StopCourse(const std::string& courseId, std::string& error);
