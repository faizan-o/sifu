/* DesignerState.h */
#pragma once

#include "../../../types/types.h"

enum class DesignerMode {
    EditCard,        // a card is selected and its designer is shown
    ChooseCardType   // "+ Add new card" was pressed, the card type picker is shown
};

struct DesignerState {
    TLesson lesson;
    string path;                 // its file in decks/created, "" until first saved
    int selected = -1;
    DesignerMode mode = DesignerMode::EditCard;
    bool unsaved = false;
    bool askForName = false;     // open the deck settings once (new decks)

    // Undo history: full lesson snapshots taken whenever an edit is finished.
    vector<TLesson> undoStack;
    vector<TLesson> redoStack;
    TLesson committed;
};

// Options shown in the properties dropdowns, indexed by TCard::layout / TCard::background.
extern const char* const LayoutOptions[];
extern const int LayoutOptionCount;
extern const char* const BackgroundOptions[];
extern const int BackgroundOptionCount;
extern const char* const CardTypeLabels[];   // indexed by CardType
extern const int CardTypeCount;

DesignerState& Designer();

TCard* SelectedCard();
void SelectCard(int index);
void OpenCardTypePicker();
void AddCard(CardType type);
void DeleteSelectedCard();
void MoveCard(int from, int to);
void ChangeCardType(TCard& card, CardType type);

bool CanUndo();
bool CanRedo();
void Undo();
void Redo();

// Records a history entry if the lesson changed. Call once per frame;
// edits are only recorded once no widget is active, so typing a word is one undo step.
void CommitHistory(bool force = false);
void MarkSaved();

// Loads a deck file, replacing what was there and clearing the undo history.
bool OpenDeckInDesigner(const string& path, string& error);

// Writes the deck to its file in decks/created and marks it saved.
// Shows a message and returns false if that failed.
bool SaveDesignerDeck();

// Call after deleting a deck file: starts over if it was the open one.
void ForgetDeckInDesigner(const string& path);
