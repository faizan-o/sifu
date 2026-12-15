/* DeckFolders.h
 *
 * Where the program keeps its files, next to Fractal.exe:
 *
 *   decks/profile.fractal           the student's name and weekly goal (see Profile.h)
 *   decks/created/                  decks you make in the Lesson Designer, one file each
 *   decks/study/                    courses you imported
 *   decks/study/evaluator.fractal   ids of the courses you are taking (see Evaluator.h)
 *   decks/study/progress.fractal    lessons, scores and study time (see Progress.h)
 */
#pragma once

#include <string>

// Full paths (UTF-8). The folder is created if it does not exist yet.
std::string DecksFolder();
std::string CreatedFolder();
std::string StudyFolder();

inline const char* const EvaluatorFileName = "evaluator.fractal";
inline const char* const ProgressFileName = "progress.fractal";
inline const char* const ProfileFileName = "profile.fractal";
