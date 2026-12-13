/* MyDecksGrid.cpp */
#include "MyDecksGrid.h"
#include "../../../actions/DeckActions.h"
#include "../../../components/decks/DeckCard/DeckCard.h"
#include "../../../components/shared/text/Text.h"
#include "../../../components/shared/constants/MyDecksConstants.h"
#include "../../../data/DeckData.h"
#include <algorithm>
#include <imgui.h>

void MyDecksGrid(int page)
{
    const float k = TextScale();
    const ImVec2 start = ImGui::GetCursorPos();
    const float availX = ImGui::GetContentRegionAvail().x;

    const float padX = Constants::BodyPaddingX * k;
    const float gap = Constants::DeckGridGap * k;
    const float cardH = Constants::DeckCardHeight * k;
    const float minCardW = Constants::DeckCardMinWidth * k;

    // How many cards fit side by side? Then share the width equally between them.
    const float usable = availX - padX * 2.0f;
    const int columns = std::clamp(static_cast<int>((usable + gap) / (minCardW + gap)), 1, Constants::DeckGridMaxColumns);
    const float cardW = (usable - gap * (columns - 1)) / columns;

    const std::vector<DeckData> decks = MyDecks();
    const int first = (page - 1) * Constants::DecksPerPage;
    const int count = std::clamp(static_cast<int>(decks.size()) - first, 0, Constants::DecksPerPage);
    const int rows = (count + columns - 1) / columns;

    for (int i = 0; i < count; i++)
    {
        const int row = i / columns;
        const int col = i % columns;
        const ImVec2 pos(start.x + padX + col * (cardW + gap), start.y + row * (cardH + gap));

        const DeckData& deck = decks[first + i];
        const DeckAction action = DeckCard(i, deck, pos, ImVec2(cardW, cardH));
        switch (action)
        {
        case DeckAction::Open:
        case DeckAction::Edit:   OpenCourseAction(deck.path); break;
        case DeckAction::Export: ExportDeckAction(deck.path); break;
        case DeckAction::Delete: DeleteDeckAction(deck.path, deck.title); break;
        case DeckAction::None:   break;
        }
    }

    // reserve the space of this section
    const float height = rows > 0 ? rows * cardH + (rows - 1) * gap : 0.0f;
    ImGui::SetCursorPos(start);
    ImGui::Dummy(ImVec2(availX, height));
}
