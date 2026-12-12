/* DeckActions.h
 *
 * What the deck buttons do, shared by every screen that has one. Problems are
 * shown to the user in a dialog.
 */
#pragma once

#include <string>

// "+ New deck": writes an empty deck to decks/created and opens it in the designer.
void NewDeckAction();

// Opens a deck file from decks/created in the designer.
void OpenDeckAction(const std::string& path);

// Shows the deck in the designer as students will see it, from this card on.
// Unsaved changes are included.
void PreviewDeckAction(int cardIndex);

// Asks where to save, then copies the deck file there.
void ExportDeckAction(const std::string& path);

// Asks first, then deletes the deck file.
void DeleteDeckAction(const std::string& path, const std::string& title);

// Asks for a file, copies it into decks/study and shows its lessons.
void ImportDeckAction();

// Shows the introduction of a lesson (one deck of a course in decks/study).
void OpenLessonAction(const std::string& courseId, const std::string& deckId);

// Goes straight to the card the student stopped at.
void ResumeLessonAction(const std::string& courseId, const std::string& deckId);

// Shows the lessons that match `text` in Explore. "" shows all of them.
void SearchLessonsAction(const std::string& text);
