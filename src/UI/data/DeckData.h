/* DeckData.h */
#pragma once

#include <string>
#include <vector>
#include "../components/shared/plot/PlotThumbnail.h"

// What one deck looks like to the UI.
struct DeckData {
    std::string subject;
    std::string title;
    std::string description;
    std::string edited;      // e.g. "Nov 17"
    int cards = 0;
    int minutes = 0;
    PlotKind plot = PlotKind::Arch;
    PlotTint tint = PlotTint::Green;
};

// PLACEHOLDER data so the screen has something to show. There is no storage/backend yet:
// when there is one, only this function needs to change.
const std::vector<DeckData>& MockDecks();
