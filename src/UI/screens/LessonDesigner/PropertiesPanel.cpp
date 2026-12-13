/* PropertiesPanel.cpp
 *
 * Right hand "Properties" panel for the selected card.
 */

#include "LessonDesigner.h"
#include "DesignerState.h"
#include "../../components/standalone/designer-widgets/DesignerWidgets.h"
#include "../../components/shared/constants/Colors.h"
#include "../../components/shared/fonts/Font.h"

#include <imgui.h>

using namespace UI;

namespace {
    const char* const OffOn[] = { "Off", "On" };

    const char* TeachingTip(CardType type) {
        switch (type) {
        case CardType::MultipleChoice:
            return "Use a misconception as a distractor to deepen understanding.";
        case CardType::Ordering:
            return "Start with a clear sequence. Students will see the items shuffled.";
        case CardType::Circuit:
            return "Name the inputs after something real, like door and alarm. It makes the table easier to understand.";
        case CardType::Predict:
            return "Stop where students often guess wrong: inside a loop, or after a variable changes twice.";
        case CardType::TimeBomb:
            return "Ask things students have already practised. About 6 seconds per question feels exciting, not unfair.";
        case CardType::Grid:
            return "Start with a short way and two or three empty lines. Add a loop once students know the commands.";
        case CardType::FillBlank:
            return "Leave blank only what this card is about. One to three blanks are enough.";
        case CardType::Explanation:
        default:
            return "One idea per card. Short sentences are easier to remember.";
        }
    }

    void McqSettings(TCard& card, float width) {
        SectionLabel("ANSWER SETTINGS");
        Gap(4.0f);

        FieldLabel("Layout");
        Dropdown("##layout", card.layout, LayoutOptions, LayoutOptionCount, width);
        Gap(6.0f);

        FieldLabel("Allow multiple answers");
        int multiple = card.allowMultiple ? 1 : 0;
        if (Dropdown("##multiple", multiple, OffOn, 2, width)) {
            card.allowMultiple = (multiple == 1);
            EnsureOneCorrectAnswer(card);
        }
        Gap(10.0f);

        CheckToggle("Show answer explanation", card.showExplanation);
        Gap(4.0f);
        CheckToggle("Shuffle answer options", card.shuffleOptions);
    }

    void ContentSettings(TCard& card, float width) {
        SectionLabel("CONTENT SETTINGS");
        Gap(4.0f);

        FieldLabel("Layout");
        Dropdown("##layout", card.layout, LayoutOptions, LayoutOptionCount, width);
        Gap(6.0f);

        FieldLabel("Background");
        Dropdown("##background", card.background, BackgroundOptions, BackgroundOptionCount, width);
        Gap(10.0f);

        CheckToggle("Show card number", card.showCardNumber);
        Gap(4.0f);
        CheckToggle("Allow student navigation", card.allowNavigation);
    }
}

void PropertiesPanel(TCard& card) {
    const float statusHeight = S(24.0f);

    UI::Text("Properties", 17.0f, Font::Bold, Colors::PrimaryDarkColor);
    Gap(10.0f);

    // Settings scroll if the window is short; the status line stays at the bottom.
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
    ImGui::BeginChild("##properties_scroll", ImVec2(0.0f, ImGui::GetContentRegionAvail().y - statusHeight));
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();

    // Leave room for a scrollbar so fields never sit under it.
    const float width = ImGui::GetContentRegionAvail().x - S(4.0f);

    // ---- Card settings ----------------------------------------------------
    SectionLabel("CARD SETTINGS");
    Gap(4.0f);

    FieldLabel("Card type");
    int type = (int)card.type;
    if (Dropdown("##card_type", type, CardTypeLabels, CardTypeCount, width))
        ChangeCardType(card, (CardType)type);
    Gap(6.0f);

    FieldLabel("Card title");
    TextField("##card_title", card.title, width, "Name shown in the sidebar");

    Divider();

    // ---- Type specific settings -------------------------------------------
    if (card.type == CardType::MultipleChoice)
        McqSettings(card, width);
    else
        ContentSettings(card, width);

    Divider();

    // ---- Teaching tip -----------------------------------------------------
    SectionLabel("TEACHING TIP");
    Gap(2.0f);
    Hint(TeachingTip(card.type));

    ImGui::EndChild();

    // ---- Status -----------------------------------------------------------
    Gap(4.0f);
    Hint(Designer().unsaved ? "Unsaved changes \xC2\xB7 Ctrl+S to save" : "All changes saved");
}
