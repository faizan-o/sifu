/* CourseSettings.cpp
 *
 * Main area when the course itself, a module or a deck is selected in the sidebar.
 */

#include "LessonDesigner.h"
#include "DesignerState.h"
#include "../../components/standalone/designer-widgets/DesignerWidgets.h"

#include <imgui.h>

using namespace UI;

namespace {
    const char* const Levels[] = { "Not set", "Beginner", "Intermediate", "Advanced" };
    const int LevelCount = 4;

    const ImVec2 ButtonSize(float width) { return ImVec2(S(width), S(36.0f)); }

    void Field(const char* label, const char* id, string& value, const char* hint) {
        FieldLabel(label);
        TextField(id, value, ImGui::GetContentRegionAvail().x, hint);
        Gap(8.0f);
    }

    // "Move up" and "Move down". Returns -1, 1, or 0 when neither was clicked.
    int MoveButtons(bool canMoveUp, bool canMoveDown) {
        int step = 0;
        ImGui::SameLine(0.0f, S(10.0f));
        if (FlatButton("Move up", ButtonSize(96.0f), ButtonKind::Neutral, false, canMoveUp))
            step = -1;
        ImGui::SameLine(0.0f, S(10.0f));
        if (FlatButton("Move down", ButtonSize(108.0f), ButtonKind::Neutral, false, canMoveDown))
            step = 1;
        return step;
    }

    void BeginPage(const char* title, const string& id) {
        DesignerPageTitle(title);
        BeginScrollArea(0.0f);
        ImGui::PushID(id.c_str());       // another module or deck has its own text fields
        BeginPanel("##settings");
    }

    void EndPage() {
        EndPanel();
        ImGui::PopID();
        EndScrollArea();
    }
}

void CourseSettingsScreen() {
    TCourse& course = Designer().course;
    BeginPage("Course settings", "course");

    Field("Course title", "##title", course.title, "e.g. Programming Fundamentals");
    Field("Description", "##description", course.description, "One line shown on the course");
    Field("Subject", "##subject", course.category, "e.g. Physics");

    FieldLabel("Level");
    int level = 0;
    for (int i = 1; i < LevelCount; i++)
        if (course.level == Levels[i])
            level = i;
    if (Dropdown("##level", level, Levels, LevelCount, ImGui::GetContentRegionAvail().x))
        course.level = level == 0 ? "" : Levels[level];
    Gap(8.0f);

    Field("Author", "##author", course.author, "Who made it");
    Gap(6.0f);
    const bool add = FlatButton("+ Add module", ButtonSize(130.0f), ButtonKind::Primary);
    EndPage();

    if (add)
        AddModule();
}

void ModuleSettingsScreen(TModule& module) {
    const string id = module.id;
    BeginPage("Module settings", id);

    Field("Module title", "##title", module.title, "e.g. Loops and conditions");
    Field("Description", "##description", module.description, "What this part of the course is about");
    Gap(6.0f);
    const bool add = FlatButton("+ Add deck", ButtonSize(120.0f), ButtonKind::Primary);
    const int step = MoveButtons(CanMoveSelectedModule(-1), CanMoveSelectedModule(1));
    EndPage();

    // Last, because `module` is not valid any more after these.
    if (add)
        AddDeck(id);
    else if (step != 0)
        MoveSelectedModule(step);
}

void DeckSettingsScreen(TDeck& deck) {
    const string id = deck.id;
    BeginPage("Deck settings", id);

    Field("Deck name", "##name", deck.name, "e.g. Loops");
    Field("Description", "##description", deck.description, "One line shown on the deck");
    Field("Symbol", "##icon", deck.icon, "A few characters, e.g. for or *p");
    Gap(6.0f);
    const bool add = FlatButton("+ Add card", ButtonSize(120.0f), ButtonKind::Primary);
    const int step = MoveButtons(CanMoveSelectedDeck(-1), CanMoveSelectedDeck(1));
    EndPage();

    if (add)
        OpenCardTypePicker(id);
    else if (step != 0)
        MoveSelectedDeck(step);
}
