/* CourseWriter.h
 *
 * Writes a TCourse as a Fractal course file (docs/course-file-format.md,
 * section 5). The reverse of CourseParser:
 *
 *   TCourse  --WriteCourseText-->  text  --SaveCourseFile-->  disk
 *
 * The same course always produces the same text, so git diffs stay small.
 */
#pragma once

#include <string>

#include "../../types/types.h"

// The whole file as text. Only images some card still uses are registered.
std::string WriteCourseText(const TCourse& course);

// Writes to "<path>.tmp" first, then replaces `path`, so a crash halfway
// through never destroys the last good copy. Creates missing folders.
// On failure returns false and fills `error`.
bool WriteFileSafely(const std::string& path, const std::string& text, std::string& error);

// WriteFileSafely with the course as text.
bool SaveCourseFile(const TCourse& course, const std::string& path, std::string& error);

// "2026-12-10T09:30:00Z" for the current time (UTC).
std::string CurrentTimestamp();

// A random 16-character hex id, used for course_id.
std::string NewCourseId();
