/* LessonDesignSidebar.cpp
 *
 * The course as a tree: course > modules > decks > cards. Clicking a name selects
 * it, and the main area then shows its settings. The arrow opens or closes it.
 */

#include <imgui.h>
#include <functional>
#include <string>
#include <utility>

#include "LessonDesignSidebar.h"
#include "../designer-widgets/DesignerWidgets.h"
#include "../lesson-card-item/LessonCardItem.h"
#include "../../shared/constants/Colors.h"
#include "../../shared/fonts/Font.h"
#include "../../../dialogs/Dialog.h"
#include "../../../screens/LessonDesigner/DesignerState.h"
#include "../../../../backend/storage/DeckStorage.h"

using namespace UI;

namespace {
    inline const string DragToReorder = "Drag cards to reorder";

    constexpr float BottomAreaHeight = 92.0f;
    constexpr float Indent = 12.0f;          // per level

    // What was clicked. Runs after the tree is drawn, because it can change the tree.
    std::function<void()> g_Clicked;

    string Count(int n, const char* one, const char* many) {
        return std::to_string(n) + " " + (n == 1 ? one : many);
    }

    void MoveRight(float px) { ImGui::SetCursorPosX(ImGui::GetCursorPosX() + S(px)); }

    // Roughly 100 seconds per card.
    int EstimatedMinutes(int count) {
        return (count * 5 + 2) / 3;
    }

    // A module or deck: arrow, name, and how many things are in it.
    void BranchRow(const string& id, const string& name, int children, bool selected, int level,
                   ImFont* font, float px, const std::function<void()>& select) {
        std::set<string>& expanded = Designer().expanded;
        const bool open = expanded.count(id) > 0;

        MoveRight(Indent * level);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const ImVec2 size(ImGui::GetContentRegionAvail().x, S(30.0f));
        const float arrowW = S(20.0f);

        const bool clicked = ImGui::InvisibleButton("##row", size);
        HandCursorIfHovered();
        const bool hovered = ImGui::IsItemHovered();

        ImDrawList* dl = ImGui::GetWindowDrawList();
        if (selected || hovered)
            dl->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y), ImGui::ColorConvertFloat4ToU32(
                selected ? Colors::PrimaryLightBackground : WithAlpha(Colors::PrimaryLightBackground, 0.5f)), S(6.0f));

        // Arrow: right when closed, down when open.
        const ImVec2 c(p.x + arrowW * 0.5f, p.y + size.y * 0.5f);
        const float r = S(3.5f);
        const ImU32 gray = ImGui::ColorConvertFloat4ToU32(Colors::Gray);
        if (open)
            dl->AddTriangleFilled(ImVec2(c.x - r, c.y - r * 0.6f), ImVec2(c.x + r, c.y - r * 0.6f), ImVec2(c.x, c.y + r * 0.8f), gray);
        else
            dl->AddTriangleFilled(ImVec2(c.x - r * 0.6f, c.y - r), ImVec2(c.x + r * 0.8f, c.y), ImVec2(c.x - r * 0.6f, c.y + r), gray);

        const string count = std::to_string(children);
        const ImVec2 countSize = MeasureText(count, Font::Regular, 10.5f);
        const float countX = p.x + size.x - S(8.0f) - countSize.x;
        DrawLabel(ImVec2(countX, p.y + (size.y - countSize.y) * 0.5f), count, 10.5f, Font::Regular, Colors::Gray);

        const float textX = p.x + arrowW;
        const string text = FitLabel(name, font, px, countX - S(6.0f) - textX);
        const float textH = MeasureText(text, font, px).y;
        DrawLabel(ImVec2(textX, p.y + (size.y - textH) * 0.5f), text, px, font, Colors::PrimaryDarkColor);

        if (clicked) {
            if (ImGui::GetIO().MousePos.x < p.x + arrowW) {
                if (open) expanded.erase(id);
                else      expanded.insert(id);
            }
            else {
                g_Clicked = select;
            }
        }
    }

    // "+ Add deck", in line with the rows it adds to.
    bool AddRow(const char* label, int level) {
        MoveRight(Indent * level + 6.0f);
        const bool clicked = LinkButton("##add", label, Colors::PrimaryLightColor, 11.5f);
        Gap(4.0f);
        return clicked;
    }

    void CardRows(const TDeck& deck) {
        const DesignerState& state = Designer();
        const bool showSelection = state.mode == DesignerMode::EditCard && deck.id == state.deckId;
        const string deckId = deck.id;
        const int count = (int)deck.cards.size();

        for (int i = 0; i < count; i++) {
            MoveRight(Indent * 2);
            const LessonCardItemResult row = LessonCardItem(deck.cards[i], i, showSelection && i == state.selected,
                ImGui::GetContentRegionAvail().x);

            if (row.pressed)
                g_Clicked = [deckId, i]() { SelectCard(deckId, i); };

            // Dragging past a neighbour swaps the two cards. Rows use the card id
            // as their ImGui id, so the drag follows the card to its new place.
            if (row.dragging) {
                const float mouseY = ImGui::GetIO().MousePos.y;
                if (mouseY < row.min.y && i > 0)
                    g_Clicked = [deckId, i]() { MoveCard(deckId, i, i - 1); };
                else if (mouseY > row.max.y && i < count - 1)
                    g_Clicked = [deckId, i]() { MoveCard(deckId, i, i + 1); };
            }
        }
    }

    void DeckBranch(const TDeck& deck) {
        const DesignerState& state = Designer();
        const string id = deck.id;
        const bool current = id == state.deckId;
        const bool selected = current && (state.mode == DesignerMode::EditDeck || state.mode == DesignerMode::ChooseCardType);

        ImGui::PushID(id.c_str());
        BranchRow(id, deck.name.empty() ? "Untitled deck" : deck.name, (int)deck.cards.size(), selected, 1,
            Font::Medium, 12.5f, [id]() { SelectDeck(id); });
        if (state.expanded.count(id)) {
            CardRows(deck);
            if (AddRow("+ Add card", 2))
                g_Clicked = [id]() { OpenCardTypePicker(id); };
        }
        ImGui::PopID();
    }

    void ModuleBranch(const TModule& module) {
        const DesignerState& state = Designer();
        const string id = module.id;
        const bool selected = id == state.moduleId && state.mode == DesignerMode::EditModule;

        ImGui::PushID(id.c_str());
        BranchRow(id, module.title.empty() ? "Untitled module" : module.title, (int)module.decks.size(), selected, 0,
            Font::Bold, 12.5f, [id]() { SelectModule(id); });
        if (state.expanded.count(id)) {
            for (const TDeck& deck : module.decks)
                DeckBranch(deck);
            if (AddRow("+ Add deck", 1))
                g_Clicked = [id]() { AddDeck(id); };
        }
        ImGui::PopID();
    }

    // The root of the tree.
    void CourseRow() {
        const DesignerState& state = Designer();
        const TCourse& course = state.course;
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const ImVec2 size(ImGui::GetContentRegionAvail().x, S(46.0f));

        if (ImGui::InvisibleButton("##course", size))
            g_Clicked = SelectCourse;
        HandCursorIfHovered();

        const bool selected = state.mode == DesignerMode::EditCourse;
        if (selected || ImGui::IsItemHovered())
            ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y), ImGui::ColorConvertFloat4ToU32(
                selected ? Colors::PrimaryLightBackground : WithAlpha(Colors::PrimaryLightBackground, 0.5f)), S(6.0f));

        const float textW = size.x - S(16.0f);
        const string meta = Count((int)course.modules.size(), "module", "modules") + " \xC2\xB7 " +
            Count(DeckCount(course), "deck", "decks");
        DrawLabel(ImVec2(p.x + S(8.0f), p.y + S(5.0f)),
            FitLabel(course.title.empty() ? "Untitled" : course.title, Font::Bold, 16.0f, textW), 16.0f, Font::Bold, Colors::PrimaryDarkColor);
        DrawLabel(ImVec2(p.x + S(8.0f), p.y + S(27.0f)), FitLabel(meta, Font::Regular, 11.0f, textW),
            11.0f, Font::Regular, Colors::Gray);
    }

    // Deletes whatever is selected. Asks first when that takes other things with it.
    void DeleteLink() {
        const DesignerMode mode = Designer().mode;
        const TModule* module = mode == DesignerMode::EditModule ? SelectedModule() : nullptr;
        const TDeck* deck = mode == DesignerMode::EditDeck ? SelectedDeck() : nullptr;
        const TCard* card = mode == DesignerMode::EditCard ? SelectedCard() : nullptr;

        if (!module && !deck && !card) {
            UI::Text("Delete selected", 11.0f, Font::Medium, WithAlpha(Colors::Danger, 0.35f));
            return;
        }

        const char* label = module ? "Delete selected module" : deck ? "Delete selected deck" : "Delete selected card";
        if (!LinkButton("##delete", label, Colors::Danger, 11.0f))
            return;

        if (module && !module->decks.empty())
            ShowConfirm("Delete this module?", "\"" + module->title + "\" and its " +
                Count((int)module->decks.size(), "deck", "decks") + " will be removed from the course.", "Delete", DeleteSelectedModule);
        else if (module)
            g_Clicked = DeleteSelectedModule;
        else if (deck && !deck->cards.empty())
            ShowConfirm("Delete this deck?", "\"" + deck->name + "\" and its " +
                Count((int)deck->cards.size(), "card", "cards") + " will be removed from the course.", "Delete", DeleteSelectedDeck);
        else if (deck)
            g_Clicked = DeleteSelectedDeck;
        else
            g_Clicked = DeleteSelectedCard;
    }
}

void LessonDesignSidebar() {
    const TCourse& course = Designer().course;

    SectionLabel("COURSE");
    CourseRow();
    Gap(2.0f);

    // ---- Tree (scrolls on its own) ----------------------------------------
    const float listHeight = ImGui::GetContentRegionAvail().y - S(BottomAreaHeight);

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, S(3.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, S(6.0f));
    ImGui::BeginChild("##course_tree", ImVec2(0.0f, listHeight > 0.0f ? listHeight : 1.0f));
    for (const TModule& module : course.modules)
        ModuleBranch(module);
    if (AddRow("+ Add module", 0))
        g_Clicked = AddModule;
    ImGui::EndChild();
    ImGui::PopStyleVar(2);

    // ---- Footer -----------------------------------------------------------
    Gap(6.0f);
    {
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float lineH = MeasureText(DragToReorder, Font::Regular, 11.0f).y;
        DrawGrip(ImGui::GetWindowDrawList(), ImVec2(p.x + S(4.0f), p.y + lineH * 0.5f), lineH * 0.8f,
            ImGui::ColorConvertFloat4ToU32(Colors::Gray));
        ImGui::SetCursorScreenPos(ImVec2(p.x + S(14.0f), p.y));
        UI::Text(DragToReorder, 11.0f, Font::Regular, Colors::Gray);
    }

    Divider();

    const int cards = CardCount(course);
    UI::Text(Count(cards, "card", "cards") + " \xC2\xB7 Approx. " + Count(EstimatedMinutes(cards), "minute", "minutes"),
        11.0f, Font::Regular, Colors::Gray);
    Gap(2.0f);
    DeleteLink();

    if (g_Clicked)
        std::exchange(g_Clicked, nullptr)();
}
