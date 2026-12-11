/* MockDecks.cpp */
#include "DeckData.h"

// Change to true to fill the library with the 6 sample decks (to see the card grid).
// false = a brand-new, empty library (shows the "Your next big idea starts here." page).
constexpr bool kUseSampleDecks = false;

const std::vector<DeckData>& MockDecks()
{
    static const std::vector<DeckData> none;
    if (!kUseSampleDecks)
        return none;

    static const std::string desc = "Build intuition through interactive lessons.";
    static const std::string alt = "Discover patterns, one idea at a time.";

    static const std::vector<DeckData> decks = {
        { "Physics",   "Forces in Motion",     desc, "Nov 17", 12, 20, PlotKind::Arch, PlotTint::Green  },
        { "Maths",     "Fractions Visualized", alt,  "Nov 16", 12, 20, PlotKind::Line, PlotTint::Yellow },
        { "Physics",   "Waves & Sound",        desc, "Nov 15", 12, 20, PlotKind::Wave, PlotTint::Green  },
        { "Astronomy", "Solar System Explorer", desc, "Nov 14", 12, 20, PlotKind::Arch, PlotTint::Green  },
        { "Maths",     "Introduction to Algebra", alt, "Nov 13", 12, 20, PlotKind::Line, PlotTint::Yellow },
        { "Physics",   "Energy & Work",        desc, "Nov 12", 12, 20, PlotKind::Wave, PlotTint::Green  },
    };
    return decks;
}
