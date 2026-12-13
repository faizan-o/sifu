/* mock_data.h */
#pragma once

#include "../types/types.h"
#include "../types/GridWorld.h"

// Fills in the content a brand new card of `type` starts with.
inline void FillCardDefaults(TCourse& course, TCard& card) {
    if (card.type == CardType::MultipleChoice && card.options.empty()) {
        card.options.push_back({ course.NewId(), "", true });
        card.options.push_back({ course.NewId(), "", false });
    }

    if (card.type == CardType::Circuit && card.circuitInputs.empty()) {
        card.circuitInputs = { "A", "B" };
        card.circuitOutputs = { { "Q", "0001" } };       // A AND B
    }

    if (card.type == CardType::Grid && card.gridLines.empty())
        card.gridLines = DefaultGridLines();

    if (card.type == CardType::TimeBomb && card.bombQuestions.empty())
        card.bombQuestions.push_back({ course.NewId() });

    if (card.type == CardType::Ordering && card.items.empty()) {
        card.items.push_back({ course.NewId(), "" });
        card.items.push_back({ course.NewId(), "" });
    }
}

inline TCard NewCard(TCourse& course, CardType type) {
    TCard card;
    card.id = course.NewId();
    card.type = type;

    switch (type) {
    case CardType::Explanation:    card.title = "New explanation"; break;
    case CardType::MultipleChoice: card.title = "New question"; break;
    case CardType::Ordering:       card.title = "New ordering exercise"; break;
    case CardType::FillBlank:      card.title = "New fill in the blanks"; break;
    case CardType::Grid:           card.title = "New gem hunt"; break;
    case CardType::TimeBomb:       card.title = "New time bomb"; break;
    case CardType::Predict:        card.title = "New prediction"; break;
    case CardType::Circuit:        card.title = "New circuit"; break;
    }

    FillCardDefaults(course, card);
    return card;
}
