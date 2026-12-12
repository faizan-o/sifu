/* DeckActions.cpp */

#include "DeckActions.h"
#include "../dialogs/Dialog.h"
#include "../dialogs/FileDialog.h"
#include "../screens/LessonDesigner/DesignerState.h"
#include "../screens/explore_decks/ExploreDecksScreen.h"
#include "../screens/lesson/LessonScreen.h"
#include "../../backend/storage/DeckStorage.h"
#include "../../router/router.h"

#include <filesystem>

using std::string;

void NewDeckAction() {
    string path, error;
    if (!CreateDeck("Untitled deck", path, error) || !OpenDeckInDesigner(path, error)) {
        ShowNotice("The deck was not created", error);
        return;
    }
    Designer().askForName = true;
    GoToRoute(Screen::SCR_LESSON_DESIGNER);
}

void OpenDeckAction(const string& path) {
    string error;
    if (OpenDeckInDesigner(path, error))
        GoToRoute(Screen::SCR_LESSON_DESIGNER);
    else
        ShowNotice("The deck could not be opened", error);
}

void PreviewDeckAction(int cardIndex) {
    const DesignerState& state = Designer();
    if (state.lesson.cards.empty()) {
        ShowNotice("Nothing to preview yet", "Add a card first, then preview your lesson.");
        return;
    }
    ShowLessonPreview(state.lesson, state.path, cardIndex);
    GoToRoute(Screen::SCR_LESSON);
}

void ExportDeckAction(const string& path) {
    string destination, error;
    if (!PickExportPath(std::filesystem::u8path(path).filename().u8string(), destination))
        return;

    if (ExportDeck(path, destination, error))
        ShowNotice("Deck exported", "Saved to " + destination + "\nAnyone can open it with Import deck.");
    else
        ShowNotice("The deck was not exported", error);
}

void DeleteDeckAction(const string& path, const string& title) {
    ShowConfirm("Delete this deck?",
        "\"" + title + "\" will be removed from your computer. This cannot be undone.", "Delete",
        [path]() {
            string error;
            if (DeleteDeck(path, error))
                ForgetDeckInDesigner(path);
            else
                ShowNotice("The deck was not deleted", error);
        });
}

namespace {
    string Missing(const ImportResult& result) {
        if (result.missingImages == 0)
            return "";
        return "\n" + std::to_string(result.missingImages) +
            (result.missingImages == 1 ? " image" : " images") + " could not be copied.";
    }

    void Import(const string& source, SameId sameId);
}

void ImportDeckAction() {
    string source;
    if (PickCourseFile(source))
        Import(source, SameId::Ask);
}

namespace {
void Import(const string& source, SameId sameId) {
    const ImportResult result = ImportCourse(source, sameId);
    switch (result.status) {
    case ImportStatus::SameIdAsOther:
        ShowChoice("Is this the same course?",
            "\"" + result.title + "\" has the same id as \"" + result.otherTitle + "\", which you already have. "
            "Replace it if this is a newer version. Keep both if they are different courses.",
            "Keep both", [source]() { Import(source, SameId::KeepBoth); },
            "Replace", [source]() { Import(source, SameId::Replace); });
        return;
    case ImportStatus::Failed:
        ShowNotice("This file cannot be imported", result.error);
        return;
    case ImportStatus::AlreadyThere:
        ShowNotice("Already imported", "\"" + result.title + "\" is already in your lessons.");
        break;
    case ImportStatus::Updated:
        ShowNotice("Course updated", "Your copy of \"" + result.title + "\" was replaced with the new file." + Missing(result));
        break;
    case ImportStatus::Imported:
        ShowNotice("Course imported", "\"" + result.title + "\" is ready to study." + Missing(result));
        break;
    }
    SearchLessonsAction(result.title);
}
}

void OpenLessonAction(const string& courseId, const string& deckId) {
    ShowLessonIntro(courseId, deckId);
    GoToRoute(Screen::SCR_LESSON);
}

void ResumeLessonAction(const string& courseId, const string& deckId) {
    ShowLessonCards(courseId, deckId);
    GoToRoute(Screen::SCR_LESSON);
}

void SearchLessonsAction(const string& text) {
    SearchInExplore(text);
    GoToRoute(Screen::SCR_EXPLORE_DECKS);
}
