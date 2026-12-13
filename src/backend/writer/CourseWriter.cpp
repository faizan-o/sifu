/* CourseWriter.cpp */

#include "CourseWriter.h"
#include "../parser/CourseInterpreter.h"
#include "../../types/GridWorld.h"

#include <ctime>
#include <filesystem>
#include <fstream>
#include <random>
#include <set>
#include <sstream>

using std::string;

namespace {
    // Inside a quoted title: \" and \\ .
    string EscapeTitle(const string& s) {
        string out;
        for (char c : s) {
            if (c == '"' || c == '\\')
                out += '\\';
            if (c == '\n' || c == '\r')
                c = ' ';           // titles are one line
            out += c;
        }
        return out;
    }

    // In a property value: \n and \\ .
    string EscapeValue(const string& s) {
        string out;
        for (size_t i = 0; i < s.size(); i++) {
            const char c = s[i];
            if (c == '\\')      out += "\\\\";
            else if (c == '\n') out += "\\n";
            else if (c == '\r') { if (i + 1 < s.size() && s[i + 1] == '\n') continue; out += "\\n"; }
            else                out += c;
        }
        return out;
    }

    const char* CardTypeWord(CardType type) {
        switch (type) {
        case CardType::Explanation:    return "explanation";
        case CardType::MultipleChoice: return "mcq";
        case CardType::Ordering:       return "ordering";
        case CardType::FillBlank:      return "fill_blank";
        case CardType::Grid:           return "grid";
        case CardType::TimeBomb:       return "time_bomb";
        case CardType::Predict:        return "predict";
        case CardType::Circuit:        return "circuit";
        }
        return "explanation";
    }

    // Indexes into LayoutOptions / BackgroundOptions (DesignerState.cpp).
    const char* LayoutWord(int layout) {
        switch (layout) {
        case 1:  return "left";
        case 2:  return "wide";
        default: return "centered";
        }
    }

    const char* BackgroundWord(int background) {
        switch (background) {
        case 1:  return "white";
        case 2:  return "mint";
        default: return "warm-white";
        }
    }

    const char* Bool(bool b) { return b ? "true" : "false"; }

    // "column, row", counted from 1
    string CellText(const TGridCell& cell) {
        return std::to_string(cell.x + 1) + ", " + std::to_string(cell.y + 1);
    }

    bool CardHasImage(const TCard& card) {
        return card.showImage && !card.imagePath.empty() &&
            (card.type == CardType::Explanation || card.type == CardType::MultipleChoice);
    }

    class Writer {
    public:
        string Run(const TCourse& course) {
            // Version 2 added images inside the file. Courses without them stay readable
            // for version 1.
            bool embedded = false;
            for (const TAsset& asset : course.assets)
                embedded = embedded || asset.data;
            Line(0, "Fractal " + std::to_string(embedded ? 2 : 1));
            Line(0, "// Saved by Fractal");
            Blank();

            Begin(0, "Course", course.title);
            Prop(0, "num_modules", std::to_string(course.modules.size()));
            Prop(0, "course_id", course.id);
            Text(0, "category", course.category);
            Text(0, "level", course.level);
            Text(0, "author", course.author);
            Text(0, "description", course.description);
            Text(0, "created", course.created);
            Text(0, "modified", course.modified);
            Prop(0, "next_id", std::to_string(course.nextId));

            // Register every image a card uses, once, in the order first used.
            std::set<string> seen;
            bool anyAsset = false;
            for (const TModule& module : course.modules)
                for (const TDeck& deck : module.decks)
                    for (const TCard& card : deck.cards)
                        if (CardHasImage(card) && seen.insert(card.imagePath).second) {
                            if (!anyAsset) { Blank(); anyAsset = true; }
                            m_Out << "#RegisterAsset \"" << EscapeTitle(card.imagePath) << "\"";
                            for (const TAsset& asset : course.assets)
                                if (asset.path == card.imagePath && asset.data)
                                    m_Out << " = " << *asset.data;
                            m_Out << "\n";
                        }

            for (const TModule& module : course.modules)
                WriteModule(module);

            Blank();
            End(0, "Course");
            return m_Out.str();
        }

    private:
        void WriteModule(const TModule& module) {
            Blank();
            Begin(1, "Module", module.title);
            Prop(1, "num_decks", std::to_string(module.decks.size()));
            Prop(1, "module_id", module.id);
            Text(1, "description", module.description);

            for (const TDeck& deck : module.decks)
                WriteDeck(deck);

            Blank();
            End(1, "Module");
        }

        void WriteDeck(const TDeck& deck) {
            Blank();
            Begin(2, "Deck", deck.name);
            Prop(2, "num_cards", std::to_string(deck.cards.size()));
            Prop(2, "deck_id", deck.id);
            Text(2, "description", deck.description);
            Text(2, "icon", deck.icon);

            for (const TCard& card : deck.cards)
                WriteCard(card);

            Blank();
            End(2, "Deck");
        }

        void WriteCard(const TCard& card) {
            const int d = 3;
            Blank();
            Begin(d, "Card", card.title);
            Prop(d, "card_id", "c" + std::to_string(card.id));
            Prop(d, "type", CardTypeWord(card.type));

            // Shared settings: only written when they differ from the default.
            if (card.layout != 0)        Prop(d, "layout", LayoutWord(card.layout));
            if (card.background != 0)    Prop(d, "background", BackgroundWord(card.background));
            if (!card.showCardNumber)    Prop(d, "show_number", "false");
            if (!card.allowNavigation)   Prop(d, "allow_navigation", "false");

            switch (card.type) {
            case CardType::Explanation:
                Text(d, "heading", card.heading);
                Text(d, "body", card.body);
                if (CardHasImage(card)) Text(d, "image", card.imagePath);
                break;

            case CardType::MultipleChoice:
                Text(d, "question", card.question);
                if (CardHasImage(card)) Text(d, "image", card.imagePath);
                for (const TAnswerOption& option : card.options)
                    Prop(d, "option", string(option.correct ? "correct" : "wrong") + " | " + EscapeValue(option.text));
                Text(d, "explanation", card.explanation);
                Prop(d, "allow_multiple", Bool(card.allowMultiple));
                Prop(d, "show_explanation", Bool(card.showExplanation));
                Prop(d, "shuffle", Bool(card.shuffleOptions));
                break;

            case CardType::Ordering:
                Text(d, "heading", card.heading);
                Text(d, "instructions", card.instructions);
                for (const TOrderItem& item : card.items)
                    Prop(d, "item", EscapeValue(item.text));
                Prop(d, "allow_retry", Bool(card.allowRetry));
                break;

            case CardType::Circuit:
                Text(d, "heading", card.heading);
                Text(d, "instructions", card.instructions);
                for (const string& input : card.circuitInputs)
                    Prop(d, "input", EscapeValue(input));
                for (const TCircuitOutput& output : card.circuitOutputs)
                    Prop(d, "output", output.values + " | " + EscapeValue(output.name));
                Prop(d, "allow_retry", Bool(card.allowRetry));
                break;

            case CardType::Predict:
                Text(d, "heading", card.heading);
                Text(d, "instructions", card.instructions);
                Code(d, card.traceCode);
                Text(d, "run_order", card.runOrder);
                for (const TBreakpoint& point : card.breakpoints) {
                    Prop(d, "stop", std::to_string(point.line + 1) + (point.output ? " | output" : " | value | " + EscapeValue(point.variable)));
                    for (const string& answer : point.answers)
                        Prop(d, "expect", EscapeValue(answer));
                }
                Prop(d, "allow_retry", Bool(card.allowRetry));
                break;

            case CardType::TimeBomb:
                Text(d, "heading", card.heading);
                Prop(d, "seconds", std::to_string(card.bombSeconds));
                for (const TBombQuestion& question : card.bombQuestions) {
                    Prop(d, "ask", EscapeValue(question.text));
                    Prop(d, "options", EscapeValue(question.options));
                    Prop(d, "answer", std::to_string(question.correct + 1));
                }
                Prop(d, "shuffle", Bool(card.shuffleOptions));
                Prop(d, "allow_retry", Bool(card.allowRetry));
                break;

            case CardType::Grid:
                Text(d, "heading", card.heading);
                Text(d, "instructions", card.instructions);
                Prop(d, "grid", std::to_string(card.gridColumns) + " x " + std::to_string(card.gridRows));
                Prop(d, "character", GridCharacterWords[card.character]);
                Prop(d, "start", CellText(card.start));
                Prop(d, "facing", GridFacingWords[card.facing]);
                for (const TGridCell& gem : card.gems)
                    Prop(d, "gem", CellText(gem));
                for (GridLine line : card.gridLines)
                    Prop(d, "line", line == GridLine::While ? "while" : line == GridLine::Inside ? "inside" : "blank");
                Prop(d, "allow_retry", Bool(card.allowRetry));
                break;

            case CardType::FillBlank:
                Text(d, "heading", card.heading);
                Text(d, "instructions", card.instructions);
                Code(d, card.code);
                for (const TOrderItem& blank : card.blanks)
                    Prop(d, "blank", EscapeValue(blank.text));
                for (const TOrderItem& extra : card.extras)
                    Prop(d, "extra", EscapeValue(extra.text));
                Prop(d, "allow_retry", Bool(card.allowRetry));
                break;
            }

            End(d, "Card");
        }

        // ---- Output helpers -------------------------------------------------

        void Line(int depth, const string& text) {
            m_Out << string(depth * 4, ' ') << text << "\n";
        }

        void Blank() { m_Out << "\n"; }

        void Begin(int depth, const char* kind, const string& title) {
            Line(depth, string("#Begin ") + kind + " \"" + EscapeTitle(title) + "\"");
        }

        void End(int depth, const char* kind) {
            Line(depth, string("#End ") + kind);
        }

        // Value already in file form (numbers, words, ids, escaped text).
        void Prop(int depth, const char* key, const string& value) {
            Line(depth, string(key) + " = " + value);
        }

        // One "code" line for each line. The | keeps the spaces in front.
        void Code(int depth, const string& code) {
            std::istringstream in(code);
            for (string line; std::getline(in, line); )
                Prop(depth, "code", "|" + EscapeValue(line));
        }

        // Optional text: skipped when empty.
        void Text(int depth, const char* key, const string& value) {
            if (!value.empty())
                Prop(depth, key, EscapeValue(value));
        }

        std::ostringstream m_Out;
    };
}

string WriteCourseText(const TCourse& course) {
    return Writer().Run(course);
}

bool WriteFileSafely(const string& path, const string& text, string& error) {
    namespace fs = std::filesystem;

    const fs::path target = fs::u8path(path);
    const fs::path temp = fs::u8path(path + ".tmp");

    std::error_code ec;
    if (target.has_parent_path())
        fs::create_directories(target.parent_path(), ec);

    {
        std::ofstream file(temp, std::ios::binary | std::ios::trunc);
        if (!file) {
            error = "could not write " + temp.u8string();
            return false;
        }
        file << text;
        if (!file.good()) {
            error = "could not finish writing " + temp.u8string();
            return false;
        }
    }

    fs::rename(temp, target, ec);   // replaces the old file
    if (ec) {
        error = "could not replace " + path + ": " + ec.message();
        return false;
    }
    return true;
}

bool SaveCourseFile(const TCourse& course, const string& path, string& error) {
    return WriteFileSafely(path, WriteCourseText(course), error);
}

string CurrentTimestamp() {
    const std::time_t now = std::time(nullptr);
    std::tm utc{};
#ifdef _WIN32
    gmtime_s(&utc, &now);
#else
    gmtime_r(&now, &utc);
#endif
    char buffer[32];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%SZ", &utc);
    return buffer;
}

string NewCourseId() {
    std::random_device device;
    std::mt19937_64 rng(((uint64_t)device() << 32) ^ device() ^ (uint64_t)std::time(nullptr));
    std::uniform_int_distribution<int> digit(0, 15);

    const char* hex = "0123456789abcdef";
    string id;
    for (int i = 0; i < 16; i++)
        id += hex[digit(rng)];
    return id;
}
