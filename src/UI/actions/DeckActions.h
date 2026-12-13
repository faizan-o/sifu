/* DeckActions.h
 *
 * What the deck buttons do, shared by every screen that has one. Problems are
 * shown to the user in a dialog.
 */
#pragma once

#include <string>

// "+ New course": writes a course with one empty module to decks/created and opens it.
void NewCourseAction();

// Opens a course file from decks/created in the designer.
void OpenCourseAction(const std::string& path);

// Shows the deck selected in the designer as students will see it, from this card on.
// Unsaved changes are included.
void PreviewDeckAction(int cardIndex);

// Asks where to save, then copies the course file there.
void ExportDeckAction(const std::string& path);

// Asks first, then deletes the course file.
void DeleteDeckAction(const std::string& path, const std::string& title);

// Asks for a file, copies it into decks/study and shows the course.
void ImportDeckAction();

// Shows a course in decks/study as a path of modules and decks.
void OpenCoursePathAction(const std::string& courseId);

// Shows the introduction of a lesson (one deck of a course in decks/study).
void OpenLessonAction(const std::string& courseId, const std::string& deckId);

// Goes straight to the card the student stopped at.
void ResumeLessonAction(const std::string& courseId, const std::string& deckId);

// Shows the courses that match `text` in Explore. "" shows all of them.
void SearchLessonsAction(const std::string& text);
