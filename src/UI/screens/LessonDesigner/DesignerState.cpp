/* DesignerState.cpp */

#include "DesignerState.h"
#include "../../../backend/mock_data.h"
#include "../../../backend/storage/DeckStorage.h"
#include "../../dialogs/Dialog.h"

#include <algorithm>
#include <imgui.h>

const char* const LayoutOptions[] = { "Centered", "Left aligned", "Wide" };
const int LayoutOptionCount = 3;

const char* const BackgroundOptions[] = { "Warm white", "White", "Mint" };
const int BackgroundOptionCount = 3;

const char* const CardTypeLabels[] = { "Text / explanation", "Multiple choice", "Drag-and-drop ordering", "Animation" };
const int CardTypeCount = 4;

namespace {
    constexpr size_t MaxHistory = 100;

    DesignerState StateFor(const TLesson& lesson, const string& path) {
        DesignerState state;
        state.lesson = lesson;
        state.committed = lesson;
        state.path = path;
        state.selected = lesson.cards.empty() ? -1 : 0;
        state.mode = lesson.cards.empty() ? DesignerMode::ChooseCardType : DesignerMode::EditCard;
        return state;
    }

    // An empty deck that has no file until it is saved.
    DesignerState BlankState() {
        TLesson lesson;
        lesson.name = "Untitled deck";
        return StateFor(lesson, "");
    }

    // Keeps the selection valid after cards were removed or the lesson was restored.
    void ClampSelection(DesignerState& s) {
        const int count = (int)s.lesson.cards.size();

        if (count == 0) {
            s.selected = -1;
            s.mode = DesignerMode::ChooseCardType;
            return;
        }

        s.selected = std::clamp(s.selected, 0, count - 1);
    }
}

DesignerState& Designer() {
    static DesignerState state = BlankState();
    return state;
}

TCard* SelectedCard() {
    DesignerState& s = Designer();
    if (s.selected < 0 || s.selected >= (int)s.lesson.cards.size())
        return nullptr;
    return &s.lesson.cards[s.selected];
}

void SelectCard(int index) {
    DesignerState& s = Designer();
    if (index < 0 || index >= (int)s.lesson.cards.size())
        return;
    s.selected = index;
    s.mode = DesignerMode::EditCard;
}

void OpenCardTypePicker() {
    Designer().mode = DesignerMode::ChooseCardType;
}

void AddCard(CardType type) {
    DesignerState& s = Designer();

    // New cards go right after the selected card, or at the end.
    int insertAt = (int)s.lesson.cards.size();
    if (s.selected >= 0 && s.selected < (int)s.lesson.cards.size())
        insertAt = s.selected + 1;

    TCard card = NewCard(s.lesson, type);
    s.lesson.cards.insert(s.lesson.cards.begin() + insertAt, card);

    s.selected = insertAt;
    s.mode = DesignerMode::EditCard;
}

void DeleteSelectedCard() {
    DesignerState& s = Designer();
    if (!SelectedCard())
        return;

    s.lesson.cards.erase(s.lesson.cards.begin() + s.selected);
    ClampSelection(s);
}

void MoveCard(int from, int to) {
    DesignerState& s = Designer();
    const int count = (int)s.lesson.cards.size();
    if (from < 0 || from >= count || to < 0 || to >= count || from == to)
        return;

    TCard card = s.lesson.cards[from];
    s.lesson.cards.erase(s.lesson.cards.begin() + from);
    s.lesson.cards.insert(s.lesson.cards.begin() + to, card);

    // Keep the same card selected.
    if (s.selected == from)
        s.selected = to;
    else if (from < s.selected && to >= s.selected)
        s.selected--;
    else if (from > s.selected && to <= s.selected)
        s.selected++;
}

void ChangeCardType(TCard& card, CardType type) {
    if (card.type == type)
        return;

    card.type = type;
    FillCardDefaults(Designer().lesson, card);
}

bool CanUndo() { return !Designer().undoStack.empty(); }
bool CanRedo() { return !Designer().redoStack.empty(); }

void CommitHistory(bool force) {
    DesignerState& s = Designer();

    if (!force && ImGui::IsAnyItemActive())
        return;

    if (s.lesson == s.committed)
        return;

    s.undoStack.push_back(s.committed);
    if (s.undoStack.size() > MaxHistory)
        s.undoStack.erase(s.undoStack.begin());

    s.redoStack.clear();
    s.committed = s.lesson;
    s.unsaved = true;
}

void Undo() {
    CommitHistory(true);

    DesignerState& s = Designer();
    if (s.undoStack.empty())
        return;

    s.redoStack.push_back(s.lesson);
    s.lesson = s.undoStack.back();
    s.undoStack.pop_back();
    s.committed = s.lesson;
    s.unsaved = true;

    if (s.mode == DesignerMode::EditCard || s.lesson.cards.empty())
        ClampSelection(s);
}

void Redo() {
    DesignerState& s = Designer();
    if (s.redoStack.empty())
        return;

    s.undoStack.push_back(s.lesson);
    s.lesson = s.redoStack.back();
    s.redoStack.pop_back();
    s.committed = s.lesson;
    s.unsaved = true;

    if (s.mode == DesignerMode::EditCard || s.lesson.cards.empty())
        ClampSelection(s);
}

void MarkSaved() {
    CommitHistory(true);
    Designer().unsaved = false;
}

bool OpenDeckInDesigner(const string& path, string& error) {
    TDeck deck;
    if (!LoadDeck(path, deck, error))
        return false;
    Designer() = StateFor(deck, path);
    return true;
}

bool SaveDesignerDeck() {
    DesignerState& s = Designer();
    CommitHistory(true);

    string error;
    if (!SaveDeck(s.path, s.lesson, error)) {
        ShowNotice("The deck was not saved", error);
        return false;
    }

    // Saving can fill in an id or a missing name; that is not an edit to undo.
    s.committed = s.lesson;
    MarkSaved();
    return true;
}

void ForgetDeckInDesigner(const string& path) {
    if (Designer().path == path)
        Designer() = BlankState();
}
