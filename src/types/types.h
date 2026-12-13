/* types.h */
#pragma once

#include <memory>

#include <string>
#include <vector>

using std::string;
using std::vector;

// The kinds of cards a lesson can contain.
enum class CardType {
    Explanation,
    MultipleChoice,
    Ordering,
    FillBlank,
    Grid,
    TimeBomb,
    Predict,
    Circuit
};

inline const char* CardTypeName(CardType type) {
    switch (type) {
    case CardType::Explanation:    return "Explanation";
    case CardType::MultipleChoice: return "Multiple choice";
    case CardType::Ordering:       return "Ordering";
    case CardType::FillBlank:      return "Fill in the blanks";
    case CardType::Grid:           return "Collect the gems";
    case CardType::TimeBomb:       return "Time bomb";
    case CardType::Predict:        return "Predict the program";
    case CardType::Circuit:        return "Build the circuit";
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

// A cell of a "collect the gems" card, counted from 0 at the top left.
struct TGridCell {
    int x = 0;
    int y = 0;
};

// One question of a "time bomb" card.
struct TBombQuestion {
    int id = 0;
    string text;
    string options;                  // "int, float, string", see SplitOptions() in TimeBomb.h
    int correct = 0;                 // which of them is right
};

// A line of the program of such a card. A loop is followed by the lines inside it.
enum class GridLine {
    Blank,           // students put a command here
    While,           // "while tile ahead"
    Inside           // a blank inside the loop above it
};

// Where a "predict the program" card stops and asks.
struct TBreakpoint {
    int id = 0;
    int line = 0;                    // from 0
    bool output = false;             // asks for what the line prints, not for a variable
    string variable;
    vector<string> answers;          // one for every time the line runs
};

// One output of a "build the circuit" card.
struct TCircuitOutput {
    string name;
    string values;                   // its column of the truth table, "0001" for A AND B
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

    // Explanation / ordering
    string heading;                  // explanation heading, ordering "exercise title"
    string body;                     // explanation text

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
    bool allowRetry = true;          // ordering and fill in the blanks

    // Fill in the blanks (also uses heading and instructions)
    string code;                     // "__" is a blank, see CodeBlanks.h
    vector<TOrderItem> blanks;       // the right answer of every blank, in order
    vector<TOrderItem> extras;       // wrong options

    // Collect the gems (also uses heading, instructions and allowRetry), see GridWorld.h
    int gridColumns = 6;
    int gridRows = 5;
    int character = 0;               // index into GridCharacterNames
    TGridCell start{ 0, 4 };
    int facing = 0;                  // index into GridFacingWords
    vector<GridLine> gridLines;      // the program students complete
    vector<TGridCell> gems;

    // Time bomb (also uses heading, shuffleOptions and allowRetry)
    int bombSeconds = 30;
    vector<TBombQuestion> bombQuestions;

    // Predict the program (also uses heading, instructions and allowRetry), see CodeTrace.h
    string traceCode;
    string runOrder;                 // "1, 2-3 x3, 5", empty = from top to bottom
    vector<TBreakpoint> breakpoints; // sorted by line

    // Build the circuit (also uses heading, instructions and allowRetry), see Circuit.h
    vector<string> circuitInputs;    // their names
    vector<TCircuitOutput> circuitOutputs;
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
};

using TDeck = TLesson;

struct TModule {
    string id;                       // module_id, e.g. "m1"
    string title;
    string description;
    vector<TDeck> decks;
};

// An image registered with #RegisterAsset. Normally it is in the course file itself.
struct TAsset {
    string path;                     // its name in the course (what cards refer to)
    string resolvedPath;             // only when it is a separate file: the path to open
    std::shared_ptr<const string> data;   // the image as base64 text. Shared, so copies of a
                                          // course (the undo history) do not copy its images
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

    // Module, deck and card ids are only unique inside their course.
    int NewId() { return nextId++; }
};

// Equality is used by the designer's undo history to detect edits.
inline bool operator==(const TAnswerOption& a, const TAnswerOption& b) {
    return a.id == b.id && a.text == b.text && a.correct == b.correct;
}

inline bool operator==(const TOrderItem& a, const TOrderItem& b) {
    return a.id == b.id && a.text == b.text;
}

inline bool operator==(const TGridCell& a, const TGridCell& b) { return a.x == b.x && a.y == b.y; }

inline bool operator==(const TBombQuestion& a, const TBombQuestion& b) {
    return a.id == b.id && a.text == b.text && a.options == b.options && a.correct == b.correct;
}

inline bool operator==(const TBreakpoint& a, const TBreakpoint& b) {
    return a.id == b.id && a.line == b.line && a.output == b.output && a.variable == b.variable && a.answers == b.answers;
}

inline bool operator==(const TCircuitOutput& a, const TCircuitOutput& b) { return a.name == b.name && a.values == b.values; }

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
        a.allowRetry == b.allowRetry && a.code == b.code &&
        a.blanks == b.blanks && a.extras == b.extras &&
        a.gridColumns == b.gridColumns && a.gridRows == b.gridRows &&
        a.character == b.character && a.start == b.start && a.gems == b.gems &&
        a.facing == b.facing && a.gridLines == b.gridLines &&
        a.bombSeconds == b.bombSeconds && a.bombQuestions == b.bombQuestions &&
        a.traceCode == b.traceCode && a.runOrder == b.runOrder && a.breakpoints == b.breakpoints &&
        a.circuitInputs == b.circuitInputs && a.circuitOutputs == b.circuitOutputs;
}

inline bool operator==(const TLesson& a, const TLesson& b) {
    return a.id == b.id && a.name == b.name && a.description == b.description &&
        a.category == b.category && a.level == b.level && a.icon == b.icon &&
        a.cards == b.cards;
}

inline bool operator!=(const TLesson& a, const TLesson& b) { return !(a == b); }

inline bool operator==(const TModule& a, const TModule& b) {
    return a.id == b.id && a.title == b.title && a.description == b.description && a.decks == b.decks;
}

// Only what the designer edits: not the dates, the next id or the list of images.
inline bool operator==(const TCourse& a, const TCourse& b) {
    return a.id == b.id && a.title == b.title && a.category == b.category && a.level == b.level &&
        a.author == b.author && a.description == b.description && a.modules == b.modules;
}
