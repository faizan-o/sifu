/* MyDecksGrid.cpp */
#include "MyDecksGrid.h"
#include "../../../components/decks/DeckCard/DeckCard.h"
#include "../../../components/shared/text/Text.h"
#include "../../../components/shared/constants/MyDecksConstants.h"
#include "../../../data/DeckData.h"
#include <algorithm>
#include <imgui.h>

void MyDecksGrid()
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

    const std::vector<DeckData>& decks = MockDecks();
    const int count = static_cast<int>(decks.size());
    const int rows = (count + columns - 1) / columns;

    for (int i = 0; i < count; i++)
    {
        const int row = i / columns;
        const int col = i % columns;
        const ImVec2 pos(start.x + padX + col * (cardW + gap), start.y + row * (cardH + gap));

        const DeckAction action = DeckCard(i, decks[i], pos, ImVec2(cardW, cardH));
        switch (action)
        {
        case DeckAction::Open:   /* TODO: open the deck   */ break;
        case DeckAction::Edit:   /* TODO: edit the deck   */ break;
        case DeckAction::Export: /* TODO: export the deck */ break;
        case DeckAction::Delete: /* TODO: delete the deck */ break;
        case DeckAction::None:   break;
        }
    }

    // reserve the space of this section
    const float height = rows > 0 ? rows * cardH + (rows - 1) * gap : 0.0f;
    ImGui::SetCursorPos(start);
    ImGui::Dummy(ImVec2(availX, height));
}
