/* Progress.h
 *
 * What the student has done so far, kept in decks/study/progress.fractal.
 * A lesson is one deck of an imported course.
 */
#pragma once

#include <map>
#include <set>
#include <string>
#include <vector>

#include "../../types/types.h"

// Dates are local time, "2026-12-12 15:04:05", so they sort as plain text.
struct LessonProgress {
    std::string courseId;
    std::string deckId;
    std::string title;            // kept so the lesson can be named if its file is gone
    int current = -1;             // id of the card to resume at
    std::set<int> done;           // ids of finished cards
    std::set<int> correct;        // questions answered right at the first try
    std::set<int> wrong;          // questions answered wrong at the first try
    double seconds = 0.0;         // study time since the lesson was last (re)started
    std::string started;
    std::string lastStudied;
    std::string completed;        // "" until the lesson was finished once
    int score = -1;               // percent at the last finish, -1 = it had no questions
};

// One deck of an imported course. Valid until the next import.
struct Lesson {
    const TCourse* course = nullptr;
    const TDeck* deck = nullptr;
};

// ---- Lessons ---------------------------------------------------------------

std::vector<Lesson> AllLessons();
bool FindLesson(const std::string& courseId, const std::string& deckId, Lesson& out);

// nullptr when the lesson was never started.
const LessonProgress* FindProgress(const Lesson& lesson);
const std::vector<LessonProgress>& AllProgress();

// ---- Path through a course -------------------------------------------------------
// Decks open one after the other, in the order of the course. Decks without cards
// never hold anything up.

// Finished at least once. Stays true when the student starts the deck over, so the
// decks after it do not lock again.
bool IsDeckPassed(const Lesson& lesson);

// Every deck before it was passed, or it was started already.
bool IsDeckUnlocked(const Lesson& lesson);

// The first deck that was not passed yet. False when there is none.
bool NextDeck(const TCourse& course, Lesson& out);

int CoursePercent(const TCourse& course);      // finished cards, 0 to 100
bool IsCourseStarted(const TCourse& course);   // any of its decks was started
bool IsCourseFinished(const TCourse& course);  // every deck was passed

// ---- One deck ----------------------------------------------------------------------

int LessonPercent(const Lesson& lesson);       // finished cards, 0 to 100
bool IsLessonStarted(const Lesson& lesson);    // started, with cards left to do
bool IsLessonCompleted(const Lesson& lesson);  // finished, and not started over since
int ResumeCard(const Lesson& lesson);          // index of the card to continue at

std::vector<Lesson> LessonsInProgress();                      // last studied first
std::vector<const LessonProgress*> CompletedLessons();        // last finished first
int LessonMinutes(const TDeck& deck);          // rough time it takes

// Percent of questions right at the first try, or -1 without questions.
// This is the only place a score is worked out: change the rules here.
int LessonScore(const LessonProgress& progress);

// Average of the final scores since `from` (a date, "" = ever), or -1 without any.
int AverageScore(const std::string& from = "");

// Finished cards of everything imported, 0 to 100.
int OverallPercent();

// ---- While studying ----------------------------------------------------------
// Changes are in memory until SaveProgress. A lesson is complete as soon as its
// last card is finished.

void StartLesson(const Lesson& lesson);        // also lists its course in evaluator.fractal
void RestartLesson(const Lesson& lesson);      // forgets the cards, keeps the last score
void SetCurrentCard(const Lesson& lesson, int cardId);
void FinishCard(const Lesson& lesson, int cardId);
void RecordAnswer(const Lesson& lesson, int cardId, bool correct);   // only the first one counts
void AddStudyTime(const Lesson& lesson, double seconds);

// Does nothing when nothing changed.
bool SaveProgress(std::string& error);

// ---- Study time ----------------------------------------------------------------

// 0 = today, -1 = yesterday, ... as "2026-12-12".
std::string DayString(int offset);
int DayOfWeek();                               // today, 0 = Monday
double SecondsStudiedOn(const std::string& day);
double SecondsStudiedThisWeek();
int StreakDays();                              // days in a row, up to today or yesterday
