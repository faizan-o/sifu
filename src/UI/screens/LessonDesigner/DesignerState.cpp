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

const char* const CardTypeLabels[] = { "Text / explanation", "Multiple choice", "Drag-and-drop ordering", "Fill in the blanks", "Collect the gems", "Time bomb", "Predict the program", "Build the circuit" };
const int CardTypeCount = 8;

namespace {
    constexpr size_t MaxHistory = 100;

    bool IsBlank(const string& text) { return text.find_first_not_of(" \t") == string::npos; }

    // Position of a module or a deck, -1 when it is not there.
    int ModuleIndex(const string& id) {
        const vector<TModule>& modules = Designer().course.modules;
        for (int i = 0; i < (int)modules.size(); i++)
            if (modules[i].id == id)
                return i;
        return -1;
    }

    int DeckIndex(const TModule& module, const string& id) {
        for (int i = 0; i < (int)module.decks.size(); i++)
            if (module.decks[i].id == id)
                return i;
        return -1;
    }

    // Selects the deck and opens the branch it is in.
    bool ChooseDeck(const string& deckId) {
        DesignerState& s = Designer();
        for (const TModule& module : s.course.modules) {
            if (DeckIndex(module, deckId) < 0)
                continue;
            s.moduleId = module.id;
            s.deckId = deckId;
            s.selected = -1;
            s.expanded.insert(module.id);
            s.expanded.insert(deckId);
            return true;
        }
        return false;
    }

    // Keeps the selection valid after something was removed or the course was restored.
    void ClampSelection() {
        DesignerState& s = Designer();
        if (s.mode == DesignerMode::EditCourse)
            return;

        const bool needsDeck = s.mode != DesignerMode::EditModule;
        if (needsDeck && !s.deckId.empty()) {
            const string deckId = s.deckId;
            const int card = s.selected;
            if (ChooseDeck(deckId)) {                // it can be in another module now
                const int count = (int)SelectedDeck()->cards.size();
                s.selected = count == 0 ? -1 : std::clamp(card, 0, count - 1);
                if (s.mode == DesignerMode::EditCard && count == 0)
                    s.mode = DesignerMode::ChooseCardType;
                return;
            }
        }

        s.deckId.clear();
        s.selected = -1;
        s.mode = SelectedModule() ? DesignerMode::EditModule : DesignerMode::EditCourse;
    }

    // Takes a course from the history. Ids given out since then are not used again.
    void Restore(const TCourse& course) {
        DesignerState& s = Designer();
        const int nextId = s.course.nextId;
        s.course = course;
        s.course.nextId = std::max(nextId, course.nextId);
        s.committed = s.course;
        s.unsaved = true;
        ClampSelection();
    }
}

DesignerState& Designer() {
    static DesignerState state;
    return state;
}

// ---- Selection ---------------------------------------------------------------

TModule* SelectedModule() {
    DesignerState& s = Designer();
    const int index = ModuleIndex(s.moduleId);
    return index < 0 ? nullptr : &s.course.modules[index];
}

TDeck* SelectedDeck() {
    TModule* module = SelectedModule();
    const int index = module ? DeckIndex(*module, Designer().deckId) : -1;
    return index < 0 ? nullptr : &module->decks[index];
}

TCard* SelectedCard() {
    TDeck* deck = SelectedDeck();
    const int index = Designer().selected;
    if (!deck || index < 0 || index >= (int)deck->cards.size())
        return nullptr;
    return &deck->cards[index];
}

void SelectCourse() {
    DesignerState& s = Designer();
    s.mode = DesignerMode::EditCourse;
    s.moduleId.clear();
    s.deckId.clear();
    s.selected = -1;
}

void SelectModule(const string& moduleId) {
    DesignerState& s = Designer();
    if (ModuleIndex(moduleId) < 0)
        return;
    s.mode = DesignerMode::EditModule;
    s.moduleId = moduleId;
    s.deckId.clear();
    s.selected = -1;
    s.expanded.insert(moduleId);
}

void SelectDeck(const string& deckId) {
    if (ChooseDeck(deckId))
        Designer().mode = DesignerMode::EditDeck;
}

void SelectCard(const string& deckId, int index) {
    if (!ChooseDeck(deckId) || index < 0 || index >= (int)SelectedDeck()->cards.size())
        return;
    Designer().selected = index;
    Designer().mode = DesignerMode::EditCard;
}

void OpenCardTypePicker(const string& deckId) {
    DesignerState& s = Designer();
    const int card = s.deckId == deckId ? s.selected : -1;    // the new card goes after it
    if (!ChooseDeck(deckId))
        return;
    s.selected = card;
    s.mode = DesignerMode::ChooseCardType;
}

// ---- Adding --------------------------------------------------------------------

void AddModule() {
    DesignerState& s = Designer();
    TModule module;
    module.id = "m" + std::to_string(s.course.NewId());
    module.title = "Module " + std::to_string(s.course.modules.size() + 1);
    s.course.modules.push_back(module);
    SelectModule(module.id);
}

void AddDeck(const string& moduleId) {
    DesignerState& s = Designer();
    const int index = ModuleIndex(moduleId);
    if (index < 0)
        return;
    TDeck deck;
    deck.id = "d" + std::to_string(s.course.NewId());
    deck.name = "Untitled deck";
    s.course.modules[index].decks.push_back(deck);
    SelectDeck(deck.id);
}

void AddCard(CardType type) {
    DesignerState& s = Designer();
    TDeck* deck = SelectedDeck();
    if (!deck)
        return;

    // New cards go right after the selected card, or at the end.
    int insertAt = (int)deck->cards.size();
    if (s.selected >= 0 && s.selected < (int)deck->cards.size())
        insertAt = s.selected + 1;

    const TCard card = NewCard(s.course, type);
    deck->cards.insert(deck->cards.begin() + insertAt, card);

    s.selected = insertAt;
    s.mode = DesignerMode::EditCard;
}

// ---- Removing ------------------------------------------------------------------

void DeleteSelectedModule() {
    DesignerState& s = Designer();
    const int index = ModuleIndex(s.moduleId);
    if (index < 0)
        return;
    s.course.modules.erase(s.course.modules.begin() + index);
    SelectCourse();
}

void DeleteSelectedDeck() {
    TModule* module = SelectedModule();
    const int index = module ? DeckIndex(*module, Designer().deckId) : -1;
    if (index < 0)
        return;
    module->decks.erase(module->decks.begin() + index);
    SelectModule(module->id);
}

void DeleteSelectedCard() {
    if (!SelectedCard())
        return;
    TDeck* deck = SelectedDeck();
    deck->cards.erase(deck->cards.begin() + Designer().selected);
    ClampSelection();
}

// ---- Moving ----------------------------------------------------------------------

bool CanMoveSelectedModule(int step) {
    const int from = ModuleIndex(Designer().moduleId);
    const int to = from + step;
    return from >= 0 && to >= 0 && to < (int)Designer().course.modules.size();
}

void MoveSelectedModule(int step) {
    if (!CanMoveSelectedModule(step))
        return;
    vector<TModule>& modules = Designer().course.modules;
    const int from = ModuleIndex(Designer().moduleId);
    std::swap(modules[from], modules[from + step]);
}

bool CanMoveSelectedDeck(int step) {
    const TModule* module = SelectedModule();
    const int from = module ? DeckIndex(*module, Designer().deckId) : -1;
    if (from < 0)
        return false;
    const int to = from + step;
    return (to >= 0 && to < (int)module->decks.size()) || CanMoveSelectedModule(step);
}

void MoveSelectedDeck(int step) {
    if (!CanMoveSelectedDeck(step))
        return;

    vector<TModule>& modules = Designer().course.modules;
    const int m = ModuleIndex(Designer().moduleId);
    vector<TDeck>& decks = modules[m].decks;
    const int from = DeckIndex(modules[m], Designer().deckId);
    const int to = from + step;
    if (to >= 0 && to < (int)decks.size()) {
        std::swap(decks[from], decks[to]);
        return;
    }

    vector<TDeck>& target = modules[m + step].decks;
    target.insert(step < 0 ? target.end() : target.begin(), decks[from]);
    decks.erase(decks.begin() + from);
    Designer().moduleId = modules[m + step].id;
    Designer().expanded.insert(modules[m + step].id);
}

void MoveCard(const string& deckId, int from, int to) {
    DesignerState& s = Designer();
    TDeck* deck = s.deckId == deckId ? SelectedDeck() : nullptr;
    const int count = deck ? (int)deck->cards.size() : 0;
    if (from < 0 || from >= count || to < 0 || to >= count || from == to)
        return;

    const TCard card = deck->cards[from];
    deck->cards.erase(deck->cards.begin() + from);
    deck->cards.insert(deck->cards.begin() + to, card);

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
    FillCardDefaults(Designer().course, card);
}

// ---- History -----------------------------------------------------------------------

bool CanUndo() { return !Designer().undoStack.empty(); }
bool CanRedo() { return !Designer().redoStack.empty(); }

void CommitHistory(bool force) {
    DesignerState& s = Designer();

    if (!force && ImGui::IsAnyItemActive())
        return;

    if (s.course == s.committed)
        return;

    s.undoStack.push_back(s.committed);
    if (s.undoStack.size() > MaxHistory)
        s.undoStack.erase(s.undoStack.begin());

    s.redoStack.clear();
    s.committed = s.course;
    s.unsaved = true;
}

void Undo() {
    CommitHistory(true);

    DesignerState& s = Designer();
    if (s.undoStack.empty())
        return;

    s.redoStack.push_back(s.course);
    const TCourse course = s.undoStack.back();
    s.undoStack.pop_back();
    Restore(course);
}

void Redo() {
    CommitHistory(true);             // a new edit clears what could be redone

    DesignerState& s = Designer();
    if (s.redoStack.empty())
        return;

    s.undoStack.push_back(s.course);
    const TCourse course = s.redoStack.back();
    s.redoStack.pop_back();
    Restore(course);
}

// ---- File ----------------------------------------------------------------------------

bool OpenCourseInDesigner(const string& path, string& error) {
    TCourse course;
    if (!LoadCourse(path, course, error))
        return false;

    DesignerState& s = Designer();
    s = DesignerState();
    s.course = course;
    s.committed = course;
    s.path = path;

    // Start at the first deck. A course without one starts at its own settings.
    for (const TModule& module : course.modules)
        s.expanded.insert(module.id);
    for (const TModule& module : course.modules) {
        if (module.decks.empty())
            continue;
        const TDeck& deck = module.decks.front();
        if (deck.cards.empty()) SelectDeck(deck.id);
        else                    SelectCard(deck.id, 0);
        break;
    }
    return true;
}

bool SaveDesignerCourse() {
    DesignerState& s = Designer();

    // Everything needs a name to be found again.
    for (size_t m = 0; m < s.course.modules.size(); m++) {
        TModule& module = s.course.modules[m];
        if (IsBlank(module.title))
            module.title = "Module " + std::to_string(m + 1);
        for (TDeck& deck : module.decks)
            if (IsBlank(deck.name))
                deck.name = "Untitled deck";
    }
    CommitHistory(true);

    string error;
    if (!SaveCourse(s.path, s.course, error)) {
        ShowNotice("The course was not saved", error);
        return false;
    }

    // Saving can change the id or a missing title; that is not an edit to undo.
    s.committed = s.course;
    s.unsaved = false;
    return true;
}

void ForgetCourseInDesigner(const string& path) {
    if (Designer().path == path)
        Designer() = DesignerState();
}
