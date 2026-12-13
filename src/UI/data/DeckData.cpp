/* DeckData.cpp */
#include "DeckData.h"
#include "../../backend/storage/DeckStorage.h"
#include "../components/shared/constants/MyDecksConstants.h"
#include <cstdlib>

namespace {
    // "2026-12-10T09:30:00Z" -> "Dec 10"
    std::string ShortDate(const std::string& timestamp)
    {
        static const char* const months[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                              "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
        if (timestamp.size() < 10)
            return "-";
        const int month = std::atoi(timestamp.substr(5, 2).c_str());
        const int day = std::atoi(timestamp.substr(8, 2).c_str());
        if (month < 1 || month > 12)
            return "-";
        return std::string(months[month - 1]) + " " + std::to_string(day);
    }
}

std::vector<DeckData> MyDecks()
{
    std::vector<DeckData> decks;
    for (const StoredCourse& stored : CreatedDecks())
    {
        const TCourse& course = stored.course;

        // Picture chosen from the id, so a course always keeps the same one.
        int look = 0;
        for (char c : course.id)
            look += static_cast<unsigned char>(c);

        DeckData deck;
        deck.path = stored.path;
        deck.subject = course.category.empty() ? "General" : course.category;
        deck.title = course.title;
        deck.description = course.description;
        deck.edited = ShortDate(course.modified);
        deck.decks = DeckCount(course);
        deck.cards = CardCount(course);
        deck.minutes = EstimateMinutes(course);
        deck.plot = static_cast<PlotKind>(look % 3);
        deck.tint = look % 2 == 0 ? PlotTint::Green : PlotTint::Yellow;
        decks.push_back(deck);
    }
    return decks;
}

int MyDecksPageCount()
{
    const int count = static_cast<int>(CreatedDecks().size());
    return count == 0 ? 1 : (count + Constants::DecksPerPage - 1) / Constants::DecksPerPage;
}
