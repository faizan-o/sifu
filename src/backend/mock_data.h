/* mock_data.h */
#pragma once

#include "../types/types.h"

// Fills in the content a brand new card of `type` starts with.
inline void FillCardDefaults(TLesson& lesson, TCard& card) {
    if (card.type == CardType::MultipleChoice && card.options.empty()) {
        card.options.push_back({ lesson.NewId(), "", true });
        card.options.push_back({ lesson.NewId(), "", false });
    }

    if (card.type == CardType::Ordering && card.items.empty()) {
        card.items.push_back({ lesson.NewId(), "" });
        card.items.push_back({ lesson.NewId(), "" });
    }
}

inline TCard NewCard(TLesson& lesson, CardType type) {
    TCard card;
    card.id = lesson.NewId();
    card.type = type;

    switch (type) {
    case CardType::Explanation:    card.title = "New explanation"; break;
    case CardType::MultipleChoice: card.title = "New question"; break;
    case CardType::Ordering:       card.title = "New ordering exercise"; break;
    case CardType::Animation:      card.title = "New animation"; break;
    }

    FillCardDefaults(lesson, card);
    return card;
}
