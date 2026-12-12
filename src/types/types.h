/* types.h */
#pragma once

#include <string>
#include <vector>

using std::string;
using std::vector;

// The kinds of cards a lesson can contain.
enum class CardType {
    Explanation,
    MultipleChoice,
    Ordering,
    Animation
};

inline const char* CardTypeName(CardType type) {
    switch (type) {
    case CardType::Explanation:    return "Explanation";
    case CardType::MultipleChoice: return "Multiple choice";
    case CardType::Ordering:       return "Ordering";
    case CardType::Animation:      return "Animation";
    }
    return "";
}

// One answer of a multiple choice question.
struct TAnswerOption {
    int id = 0;            // stable id, used as the ImGui widget id
    string text;
    bool correct = false;
};

// One step of a drag-and-drop ordering exercise (stored in the correct order).
struct TOrderItem {
    int id = 0;
    string text;
};

struct TCard {
    int id = 0;
    CardType type = CardType::Explanation;
    string title;                    // name shown in the lesson structure

    // Presentation settings shared by every card type
    int layout = 0;                  // index into LayoutOptions
    int background = 0;              // index into BackgroundOptions
    bool showCardNumber = true;
    bool allowNavigation = true;

    // Explanation / animation / ordering
    string heading;                  // explanation heading, ordering "exercise title"
    string body;                     // explanation and animation text

    // Multiple choice
    string question;
    vector<TAnswerOption> options;
    string explanation;
    string imagePath;
    bool showImage = false;
    bool allowMultiple = false;
    bool showExplanation = true;
    bool shuffleOptions = true;

    // Ordering
    string instructions;
    vector<TOrderItem> items;
    bool allowRetry = true;
};

// A deck: an ordered list of cards. This is what the lesson designer edits.
struct TLesson {
    string id;                       // deck_id in the course file, e.g. "d2"
    string name;                     // deck title
    string description;
    string category;                 // copied from the course for display
    string level;
    string icon;                     // short symbol shown on deck tiles, e.g. "if" (optional)
    vector<TCard> cards;
    int nextId = 1;

    int NewId() { return nextId++; }
};

using TDeck = TLesson;

struct TModule {
    string id;                       // module_id, e.g. "m1"
    string title;
    string description;
    vector<TDeck> decks;
};

// An image registered with #RegisterAsset "path".
struct TAsset {
    string path;                     // exactly as written in the file (what cards refer to)
    string resolvedPath;             // path to open, relative paths resolved against the course file's folder
};

struct TCourse {
    int formatVersion = 1;
    string id;                       // course_id
    string title;
    string category;
    string level;
    string author;
    string description;
    string created;
    string modified;
    int nextId = 1;
    vector<TModule> modules;
    vector<TAsset> assets;
};

// Equality is used by the designer's undo history to detect edits.
inline bool operator==(const TAnswerOption& a, const TAnswerOption& b) {
    return a.id == b.id && a.text == b.text && a.correct == b.correct;
}

inline bool operator==(const TOrderItem& a, const TOrderItem& b) {
    return a.id == b.id && a.text == b.text;
}

inline bool operator==(const TCard& a, const TCard& b) {
    return a.id == b.id && a.type == b.type && a.title == b.title &&
        a.layout == b.layout && a.background == b.background &&
        a.showCardNumber == b.showCardNumber && a.allowNavigation == b.allowNavigation &&
        a.heading == b.heading && a.body == b.body &&
        a.question == b.question && a.options == b.options &&
        a.explanation == b.explanation && a.imagePath == b.imagePath &&
        a.showImage == b.showImage && a.allowMultiple == b.allowMultiple &&
        a.showExplanation == b.showExplanation && a.shuffleOptions == b.shuffleOptions &&
        a.instructions == b.instructions && a.items == b.items &&
        a.allowRetry == b.allowRetry;
}

inline bool operator==(const TLesson& a, const TLesson& b) {
    return a.id == b.id && a.name == b.name && a.description == b.description &&
        a.category == b.category && a.level == b.level && a.icon == b.icon &&
        a.cards == b.cards && a.nextId == b.nextId;
}

inline bool operator!=(const TLesson& a, const TLesson& b) { return !(a == b); }
