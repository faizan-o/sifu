/* DeckData.h */
#pragma once

#include <string>
#include <vector>
#include "../components/shared/plot/PlotThumbnail.h"

// What one deck looks like to the UI.
struct DeckData {
    std::string path;        // its file in decks/created
    std::string subject;
    std::string title;
    std::string description;
    std::string edited;      // e.g. "Nov 17"
    int cards = 0;
    int minutes = 0;
    PlotKind plot = PlotKind::Arch;
    PlotTint tint = PlotTint::Green;
};

// Your decks (every file in decks/created), newest edit first.
std::vector<DeckData> MyDecks();

// Pages needed to show them all, at least 1.
int MyDecksPageCount();
