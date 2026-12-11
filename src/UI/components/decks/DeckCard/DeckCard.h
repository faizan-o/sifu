/* DeckCard.h */
#pragma once

#include <imgui.h>
#include "../DeckAction.h"
#include "../../../data/DeckData.h"

// One deck as a card: chart thumbnail, subject tag, title, description, info line and 4 buttons.
//   index     position of the deck in the list (makes the card's internal ID unique)
//   pos, size window-local top-left corner and size of the card
// Returns the button that was pressed this frame (DeckAction::None most of the time).
DeckAction DeckCard(int index, const DeckData& deck, ImVec2 pos, ImVec2 size);
