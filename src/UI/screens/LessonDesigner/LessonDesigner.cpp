/* LessonDesigner.cpp */

#include "LessonDesigner.h"
#include "DesignerState.h"
#include "../../actions/DeckActions.h"
#include "../../components/standalone/lesson-design-layout/LessonDesignLayout.h"
#include "../../components/standalone/designer-widgets/DesignerWidgets.h"
#include "../../components/shared/fonts/Font.h"

#include <imgui.h>

using namespace UI;

namespace {

    void HandleShortcuts() {
        const ImGuiIO& io = ImGui::GetIO();

        if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_S))
            SaveDesignerCourse();

        // While typing, Ctrl+Z belongs to the text field.
        if (io.WantTextInput)
            return;

        if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Z))
            Undo();
        else if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Y) ||
            ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_Z))
            Redo();
    }

    // The sidebar is drawn before the main area and can change the selection
    // (select / reorder / delete), so the card is looked up again here.
    TCard* CardBeingEdited() {
        if (Designer().mode != DesignerMode::EditCard)
            return nullptr;
        return SelectedCard();
    }

    void MainArea() {
        TCard* card = CardBeingEdited();
        if (!card) {
            const DesignerMode mode = Designer().mode;
            TModule* module = SelectedModule();
            TDeck* deck = SelectedDeck();
            if (mode == DesignerMode::EditModule && module)    ModuleSettingsScreen(*module);
            else if (mode == DesignerMode::EditDeck && deck)   DeckSettingsScreen(*deck);
            else if (mode == DesignerMode::ChooseCardType && deck) CardTypePickerScreen();
            else                                               CourseSettingsScreen();
            return;
        }

        switch (card->type) {
        case CardType::MultipleChoice: McqDesignerScreen(*card); break;
        case CardType::Ordering:       OrderingDesignerScreen(*card); break;
        case CardType::FillBlank:      FillBlankDesignerScreen(*card); break;
        case CardType::Grid:           GridDesignerScreen(*card); break;
        case CardType::TimeBomb:       TimeBombDesignerScreen(*card); break;
        case CardType::Predict:        PredictDesignerScreen(*card); break;
        case CardType::Circuit:        CircuitDesignerScreen(*card); break;
        case CardType::Explanation:    TextDesignerScreen(*card); break;
        }
    }

    void PropertiesArea() {
        if (TCard* card = CardBeingEdited())
            PropertiesPanel(*card);
    }
}

namespace {
    // Saves when another card, deck or module was selected since the last frame.
    void AutoSave() {
        static string last;
        const DesignerState& s = Designer();
        const TCard* card = SelectedCard();
        const string now = s.course.id + "/" + s.moduleId + "/" + s.deckId + "/" +
            (card ? std::to_string(card->id) : "") + "/" + std::to_string((int)s.mode);
        if (now == last)
            return;
        last = now;
        if (s.unsaved || !(s.course == s.committed))
            SaveDesignerCourse();
    }
}

void LessonDesignScreen(GLFWwindow* window) {
    HandleShortcuts();

    if (CardBeingEdited())
        LessonDesignLayout(window, MainArea, PropertiesArea);
    else
        LessonDesignLayout(window, MainArea, nullptr);

    CommitHistory();
    AutoSave();
}

// ---- Shared helpers ----------------------------------------------------------

void DesignerPageTitle(const string& title) {
    // "Physics 101  /  Mechanics  /  Forces in Motion"
    string place = Designer().course.title;
    if (const TModule* module = SelectedModule())
        place += "  /  " + module->title;
    if (const TDeck* deck = SelectedDeck())
        place += "  /  " + deck->name;
    PageTitle(title, FitLabel(place, Font::Regular, 12.0f, ImGui::GetContentRegionAvail().x));
    Gap(10.0f);
}

void BeginScrollArea(float footerHeight) {
    float height = ImGui::GetContentRegionAvail().y - footerHeight;
    if (height < 1.0f)
        height = 1.0f;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
    ImGui::BeginChild("##scroll_area", ImVec2(0.0f, height));
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
}

void EndScrollArea() {
    Gap(4.0f);   // keeps the panel's bottom border clear of the edge
    ImGui::EndChild();
}

float DesignerFooterHeight() { return S(62.0f); }

void DesignerFooter(const char* previewLabel) {
    const float buttonH = S(38.0f);
    const float buttonW = S(130.0f);
    const float startX = ImGui::GetCursorPosX();
    const float width = ImGui::GetContentRegionAvail().x;

    Gap(10.0f);

    if (FlatButton(previewLabel, ImVec2(buttonW, buttonH), ButtonKind::Outline))
        PreviewDeckAction(Designer().selected);

    ImGui::SameLine(startX + width - buttonW);
    if (FlatButton("Save changes", ImVec2(buttonW, buttonH), ButtonKind::Primary))
        SaveDesignerCourse();
}
