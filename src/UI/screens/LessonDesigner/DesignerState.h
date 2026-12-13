/* DesignerState.h
 *
 * The course open in the designer, and what is selected in it. The sidebar shows
 * it as a tree: course > modules > decks > cards. Module and deck ids only have
 * a meaning inside this course.
 */
#pragma once

#include "../../../types/types.h"

#include <set>

// What the main area shows.
enum class DesignerMode {
    EditCourse,      // title, subject, level, ...
    EditModule,      // the selected module's title and description
    EditDeck,        // the selected deck's name, description and symbol
    EditCard,        // a card is selected and its designer is shown
    ChooseCardType   // "+ Add card" was pressed, the card type picker is shown
};

struct DesignerState {
    TCourse course;
    string path;                 // its file in decks/created, "" until first saved
    DesignerMode mode = DesignerMode::EditCourse;
    string moduleId;             // the selected module, or the one the selected deck is in
    string deckId;               // the selected deck, or the one the selected card is in
    int selected = -1;           // the selected card in that deck
    std::set<string> expanded;   // ids of the modules and decks that are open in the sidebar
    bool unsaved = false;

    // Undo history: copies of the whole course, taken whenever an edit is finished.
    vector<TCourse> undoStack;
    vector<TCourse> redoStack;
    TCourse committed;
};

// Options shown in the properties dropdowns, indexed by TCard::layout / TCard::background.
extern const char* const LayoutOptions[];
extern const int LayoutOptionCount;
extern const char* const BackgroundOptions[];
extern const int BackgroundOptionCount;
extern const char* const CardTypeLabels[];   // indexed by CardType
extern const int CardTypeCount;

DesignerState& Designer();

// nullptr when there is none.
TModule* SelectedModule();
TDeck* SelectedDeck();
TCard* SelectedCard();

void SelectCourse();
void SelectModule(const string& moduleId);
void SelectDeck(const string& deckId);
void SelectCard(const string& deckId, int index);
void OpenCardTypePicker(const string& deckId);

// These select what they add.
void AddModule();
void AddDeck(const string& moduleId);
void AddCard(CardType type);                 // to the selected deck

// These act on what is selected.
void DeleteSelectedModule();
void DeleteSelectedDeck();
void DeleteSelectedCard();
bool CanMoveSelectedModule(int step);        // step: -1 is up, 1 is down
bool CanMoveSelectedDeck(int step);
void MoveSelectedModule(int step);
void MoveSelectedDeck(int step);             // past the end of its module: into the next one
void MoveCard(const string& deckId, int from, int to);
void ChangeCardType(TCard& card, CardType type);

bool CanUndo();
bool CanRedo();
void Undo();
void Redo();

// Records a history entry if the course changed. Call once per frame;
// edits are only recorded once no widget is active, so typing a word is one undo step.
void CommitHistory(bool force = false);

// Loads a course file, replacing what was there and clearing the undo history.
bool OpenCourseInDesigner(const string& path, string& error);

// Writes the course to its file in decks/created and marks it saved.
// Shows a message and returns false if that failed.
bool SaveDesignerCourse();

// Call after deleting a course file: starts over if it was the open one.
void ForgetCourseInDesigner(const string& path);
