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

namespace MockDetail {

    inline TCard Explanation(TLesson& lesson, const string& title, const string& heading, const string& body) {
        TCard card = NewCard(lesson, CardType::Explanation);
        card.title = title;
        card.heading = heading;
        card.body = body;
        return card;
    }

    inline TCard Animation(TLesson& lesson, const string& title, const string& body) {
        TCard card = NewCard(lesson, CardType::Animation);
        card.title = title;
        card.heading = title;
        card.body = body;
        return card;
    }

    inline TCard Mcq(TLesson& lesson, const string& title, const string& question,
        const vector<string>& answers, int correct, const string& explanation) {
        TCard card;
        card.id = lesson.NewId();
        card.type = CardType::MultipleChoice;
        card.title = title;
        card.question = question;
        card.explanation = explanation;

        for (int i = 0; i < (int)answers.size(); i++) {
            card.options.push_back({ lesson.NewId(), answers[i], i == correct });
        }
        return card;
    }

    inline TCard Ordering(TLesson& lesson, const string& title, const string& heading,
        const string& instructions, const vector<string>& steps) {
        TCard card;
        card.id = lesson.NewId();
        card.type = CardType::Ordering;
        card.title = title;
        card.heading = heading;
        card.instructions = instructions;

        for (const string& step : steps) {
            card.items.push_back({ lesson.NewId(), step });
        }
        return card;
    }
}

// Sample lesson used until lessons can be loaded from disk.
inline TLesson MakeMockLesson() {
    using namespace MockDetail;

    TLesson lesson;
    lesson.name = "Forces in Motion";
    lesson.category = "Physics";
    lesson.level = "Beginner";

    lesson.cards.push_back(Explanation(lesson, "Welcome to motion", "Welcome to motion",
        "Everything around us moves because of forces.\nIn this lesson you will find out how."));

    lesson.cards.push_back(Explanation(lesson, "What is a force?", "What is a force?",
        "A force is a push or a pull.\nForces can start, stop or change the motion of an object."));

    lesson.cards.push_back(Mcq(lesson, "Net force check", "Which situation shows an unbalanced force?",
        {
            "A book resting on a desk",
            "A ball speeding up as it rolls downhill",
            "A picture hanging still on a wall",
            "Two equal teams in a steady tug-of-war"
        },
        1,
        "The ball is accelerating, so a net force must be acting on it.\nUnbalanced forces change an object's motion."));

    lesson.cards.push_back(Ordering(lesson, "Order the experiment", "How do we investigate a force?",
        "Put the steps of the experiment in the correct order.",
        {
            "Observe the motion of the toy car",
            "Predict how a stronger push will affect it",
            "Push the car and measure the distance",
            "Compare your results with your prediction"
        }));

    lesson.cards.push_back(Animation(lesson, "Projectile in motion",
        "A ball is launched at an angle. Watch gravity bend its path into a curve."));

    lesson.cards.push_back(Mcq(lesson, "Try it yourself", "What happens to a moving object when no net force acts on it?",
        {
            "It slows down and stops",
            "It keeps moving at the same speed and direction",
            "It speeds up"
        },
        1,
        "Without a net force, velocity does not change."));

    lesson.cards.push_back(Explanation(lesson, "Friction in the real world", "Friction in the real world",
        "Friction is a force that opposes motion between two surfaces."));

    lesson.cards.push_back(Mcq(lesson, "Check your understanding", "Which force slows a sliding hockey puck?",
        {
            "Gravity",
            "Friction",
            "Magnetism"
        },
        1,
        "Friction between the puck and the ice acts against its motion."));

    lesson.cards.push_back(Explanation(lesson, "Newton's third law", "Newton's third law",
        "For every action there is an equal and opposite reaction."));

    lesson.cards.push_back(Animation(lesson, "Action and reaction",
        "Two skaters push off each other and glide apart."));

    lesson.cards.push_back(Ordering(lesson, "Rank the forces", "Rank the forces",
        "Order the pushes from weakest to strongest.",
        {
            "A feather landing on a table",
            "A hand pushing a door",
            "A car engine pulling a trailer"
        }));

    lesson.cards.push_back(Mcq(lesson, "Final quiz", "What is the unit of force?",
        {
            "Joule",
            "Newton",
            "Watt",
            "Pascal"
        },
        1,
        "Force is measured in newtons (N)."));

    return lesson;
}
