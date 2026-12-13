/* CourseInterpreter.cpp */

#include "CourseInterpreter.h"
#include "../../types/CodeBlanks.h"
#include "../../types/GridWorld.h"
#include "../../types/TimeBomb.h"
#include "../../types/CodeTrace.h"
#include "../../types/Circuit.h"

#include <sstream>

#include <cerrno>
#include <climits>
#include <cstdlib>
#include <filesystem>
#include <map>

using std::string;
using std::vector;

namespace {

    enum class BlockKind { Course, Module, Deck, Card };

    // ---- Facts about each block kind ---------------------------------------

    bool KindFromName(const string& name, BlockKind& out) {
        if (name == "Course") { out = BlockKind::Course; return true; }
        if (name == "Module") { out = BlockKind::Module; return true; }
        if (name == "Deck")   { out = BlockKind::Deck;   return true; }
        if (name == "Card")   { out = BlockKind::Card;   return true; }
        return false;
    }

    const char* KindName(BlockKind kind) {
        switch (kind) {
        case BlockKind::Course: return "Course";
        case BlockKind::Module: return "Module";
        case BlockKind::Deck:   return "Deck";
        case BlockKind::Card:   return "Card";
        }
        return "";
    }

    // The kind of block allowed directly inside `parent`. Cards hold no blocks.
    bool ChildKind(BlockKind parent, BlockKind& child) {
        switch (parent) {
        case BlockKind::Course: child = BlockKind::Module; return true;
        case BlockKind::Module: child = BlockKind::Deck;   return true;
        case BlockKind::Deck:   child = BlockKind::Card;   return true;
        case BlockKind::Card:   return false;
        }
        return false;
    }

    const char* CountKey(BlockKind kind) {
        switch (kind) {
        case BlockKind::Course: return "num_modules";
        case BlockKind::Module: return "num_decks";
        case BlockKind::Deck:   return "num_cards";
        case BlockKind::Card:   return "";
        }
        return "";
    }

    const char* IdKey(BlockKind kind) {
        switch (kind) {
        case BlockKind::Course: return "course_id";
        case BlockKind::Module: return "module_id";
        case BlockKind::Deck:   return "deck_id";
        case BlockKind::Card:   return "card_id";
        }
        return "";
    }

    // Module, deck and card ids look like m1, d2, c3. Course ids are free text.
    char IdPrefix(BlockKind kind) {
        switch (kind) {
        case BlockKind::Module: return 'm';
        case BlockKind::Deck:   return 'd';
        case BlockKind::Card:   return 'c';
        default:                return 0;
        }
    }

    // ---- Value parsing -----------------------------------------------------

    bool ParseInt(const string& s, int& out) {
        if (s.empty())
            return false;

        errno = 0;
        char* end = nullptr;
        const long value = std::strtol(s.c_str(), &end, 10);
        if (*end != '\0' || errno != 0 || value < INT_MIN || value > INT_MAX)
            return false;

        out = static_cast<int>(value);
        return true;
    }

    bool ParseBool(const string& s, bool& out) {
        if (s == "true")  { out = true;  return true; }
        if (s == "false") { out = false; return true; }
        return false;
    }

    bool ParseCardType(const string& s, CardType& out) {
        if (s == "explanation") { out = CardType::Explanation;    return true; }
        if (s == "mcq")         { out = CardType::MultipleChoice; return true; }
        if (s == "ordering")    { out = CardType::Ordering;       return true; }
        if (s == "animation")   { out = CardType::Explanation;    return true; }   // removed type, keep its text
        if (s == "fill_blank")  { out = CardType::FillBlank;      return true; }
        if (s == "grid")        { out = CardType::Grid;           return true; }
        if (s == "time_bomb")   { out = CardType::TimeBomb;       return true; }
        if (s == "predict")     { out = CardType::Predict;        return true; }
        if (s == "circuit")     { out = CardType::Circuit;        return true; }
        return false;
    }

    // Two numbers with a sign between them: "6 x 5" or "1, 5"
    bool ParsePair(const string& s, char separator, int& first, int& second) {
        std::istringstream in(s);
        int a, b;
        char sign, rest;
        if (!(in >> a >> sign >> b) || sign != separator || (in >> rest))
            return false;
        first = a;
        second = b;
        return true;
    }

    // Words map to the index of the matching designer dropdown entry
    // (LayoutOptions / BackgroundOptions in DesignerState.cpp).
    bool ParseLayout(const string& s, int& out) {
        if (s == "centered") { out = 0; return true; }
        if (s == "left")     { out = 1; return true; }
        if (s == "wide")     { out = 2; return true; }
        return false;
    }

    bool ParseBackground(const string& s, int& out) {
        if (s == "warm-white") { out = 0; return true; }
        if (s == "white")      { out = 1; return true; }
        if (s == "mint")       { out = 2; return true; }
        return false;
    }

    string Trim(const string& s) {
        const size_t begin = s.find_first_not_of(" \t");
        if (begin == string::npos)
            return "";
        const size_t end = s.find_last_not_of(" \t");
        return s.substr(begin, end - begin + 1);
    }

    string Quote(const string& s) { return "\"" + s + "\""; }

    // ---- Interpreter -------------------------------------------------------

    // One open #Begin block.
    struct Frame {
        BlockKind kind = BlockKind::Course;
        string title;
        int line = 0;

        int expectedChildren = -1;     // from num_*, -1 = not given
        bool countErrorReported = false;
        int children = 0;              // child #Begin blocks seen so far

        bool hasId = false;

        // Cards only
        bool hasType = false;
        bool hasCode = false;
        bool skip = false;             // unknown card type: drop the card at #End Card
        int imageLine = 0;
    };

    // A card that uses an image, checked against the registered assets at the end.
    struct ImageUse {
        int line;
        size_t module, deck, card;
    };

    class Interpreter {
    public:
        Interpreter(const string& baseDir, TCourse& course, vector<ParseMessage>& errors, vector<ParseMessage>& warnings)
            : m_BaseDir(baseDir), m_Course(course), m_Errors(errors), m_Warnings(warnings) {}

        bool Run(const vector<Token>& tokens) {
            if (tokens.empty() || tokens[0].type != TokenType::Header) {
                Error(1, "not a Fractal course file: line 1 must be 'Fractal <version>'");
                return false;
            }

            const int version = tokens[0].version;
            if (version > FractalFormatVersion) {
                Error(1, "this course was saved by a newer version of Fractal (format " + std::to_string(version) +
                    "). This app reads format " + std::to_string(FractalFormatVersion) + " and older");
                return false;
            }
            if (version < 1) {
                Error(1, "invalid format version " + std::to_string(version));
                return false;
            }
            m_Course.formatVersion = version;

            int lastLine = 1;
            for (size_t i = 1; i < tokens.size() && !m_Stopped; i++) {
                const Token& token = tokens[i];
                lastLine = token.line;

                switch (token.type) {
                case TokenType::Begin:         OnBegin(token); break;
                case TokenType::End:           OnEnd(token); break;
                case TokenType::RegisterAsset: OnRegisterAsset(token); break;
                case TokenType::Property:      OnProperty(token); break;
                case TokenType::Header:        Stop(token.line, "'Fractal <version>' is only allowed on line 1"); break;
                }
            }

            if (!m_Stopped) {
                // Report the innermost unclosed block: closing it is the fix.
                if (!m_Stack.empty()) {
                    const Frame& open = m_Stack.back();
                    Error(open.line, string("#Begin ") + KindName(open.kind) + " " + Quote(open.title) +
                        " is never closed (missing #End " + KindName(open.kind) + ")");
                }
                else if (!m_SawCourse) {
                    Error(lastLine, "the file has no #Begin Course block");
                }
            }

            if (m_Errors.empty())
                Finish();

            return m_Errors.empty();
        }

    private:
        // ---- Blocks ---------------------------------------------------------

        void OnBegin(const Token& token) {
            BlockKind kind;
            if (!KindFromName(token.kind, kind)) {
                string message = "unknown block kind '" + token.kind + "'. Expected Course, Module, Deck or Card";
                if (token.kind == "Asset")
                    message += ". Images are added with #RegisterAsset \"path\"";
                Stop(token.line, message);
                return;
            }

            if (m_Stack.empty()) {
                if (kind != BlockKind::Course) {
                    Stop(token.line, string("#Begin ") + KindName(kind) + " must be inside #Begin Course");
                    return;
                }
                if (m_SawCourse) {
                    Stop(token.line, "a file holds exactly one course; found a second #Begin Course");
                    return;
                }

                m_SawCourse = true;
                m_Course.title = token.text;
                Push(kind, token);
                return;
            }

            Frame& parent = m_Stack.back();
            BlockKind allowed = BlockKind::Card;

            if (!ChildKind(parent.kind, allowed)) {
                Stop(token.line, string("#Begin ") + KindName(kind) + " cannot go inside a Card. Is #End Card missing for card " +
                    Quote(parent.title) + " (line " + std::to_string(parent.line) + ")?");
                return;
            }

            if (kind != allowed) {
                Stop(token.line, string("#Begin ") + KindName(kind) + " cannot go directly inside a " + KindName(parent.kind) +
                    ". A " + KindName(parent.kind) + " holds " + KindName(allowed) + " blocks");
                return;
            }

            if (parent.expectedChildren < 0 && !parent.countErrorReported) {
                Error(token.line, string(KindName(parent.kind)) + " " + Quote(parent.title) + " must set " +
                    CountKey(parent.kind) + " before its first " + KindName(kind));
                parent.countErrorReported = true;
            }
            parent.children++;

            switch (kind) {
            case BlockKind::Module: {
                TModule module;
                module.title = token.text;
                m_Course.modules.push_back(module);
                break;
            }
            case BlockKind::Deck: {
                TDeck deck;
                deck.name = token.text;
                deck.category = m_Course.category;
                deck.level = m_Course.level;
                CurrentModule().decks.push_back(deck);
                break;
            }
            case BlockKind::Card: {
                TCard card;
                card.title = token.text;
                CurrentDeck().cards.push_back(card);
                break;
            }
            case BlockKind::Course:
                break;
            }

            Push(kind, token);
        }

        void OnEnd(const Token& token) {
            BlockKind kind;
            if (!KindFromName(token.kind, kind)) {
                Stop(token.line, "unknown block kind in '#End " + token.kind + "'");
                return;
            }

            if (m_Stack.empty()) {
                Stop(token.line, string("#End ") + KindName(kind) + " has no matching #Begin");
                return;
            }

            const Frame& top = m_Stack.back();
            if (top.kind != kind) {
                Stop(token.line, string("#End ") + KindName(kind) + " does not match #Begin " + KindName(top.kind) + " " +
                    Quote(top.title) + " (line " + std::to_string(top.line) + "). Expected #End " + KindName(top.kind));
                return;
            }

            Close(token.line);
            m_Stack.pop_back();
        }

        void Close(int endLine) {
            const Frame& f = m_Stack.back();
            const string name = string(KindName(f.kind)) + " " + Quote(f.title);

            if (!f.hasId)
                Error(f.line, name + " is missing " + IdKey(f.kind));

            if (f.kind != BlockKind::Card) {
                if (f.expectedChildren < 0) {
                    if (!f.countErrorReported)
                        Error(f.line, name + " is missing " + CountKey(f.kind));
                }
                else if (f.expectedChildren != f.children) {
                    BlockKind child = BlockKind::Card;
                    ChildKind(f.kind, child);
                    Error(endLine, name + " says " + CountKey(f.kind) + " = " + std::to_string(f.expectedChildren) +
                        " but contains " + std::to_string(f.children) + " " + KindName(child) + " block(s)");
                }
                return;
            }

            // Card
            if (f.skip) {
                CurrentDeck().cards.pop_back();
                return;
            }

            if (!f.hasType) {
                Error(f.line, name + " is missing type");
                return;
            }

            FinishCard(f);
        }

        // Type-specific checks once all of a card's properties are known.
        void FinishCard(const Frame& f) {
            TCard& card = CurrentCard();
            const string name = "Card " + Quote(f.title);

            if (card.type == CardType::MultipleChoice) {
                const int count = static_cast<int>(card.options.size());
                if (count < 2)
                    Warn(f.line, name + " has " + std::to_string(count) + " answer option(s); a question needs at least 2");
                else if (count > 6)
                    Warn(f.line, name + " has " + std::to_string(count) + " answer options; the designer supports up to 6");

                if (!card.allowMultiple && !card.options.empty()) {
                    int correct = 0;
                    for (TAnswerOption& option : card.options) {
                        if (option.correct && ++correct > 1)
                            option.correct = false;
                    }

                    if (correct == 0) {
                        card.options[0].correct = true;
                        Warn(f.line, name + " has no correct answer; the first option was marked correct");
                    }
                    else if (correct > 1) {
                        Warn(f.line, name + " has several correct answers but allow_multiple = false; only the first was kept");
                    }
                }
            }

            if (card.type == CardType::Ordering && card.items.size() < 2) {
                Warn(f.line, name + " has " + std::to_string(card.items.size()) +
                    " item(s); an ordering exercise needs at least 2");
            }

            if (card.type == CardType::Circuit) {
                if (card.circuitInputs.empty()) {
                    Warn(f.line, name + " has no input; one was added");
                    card.circuitInputs.push_back("");
                }
                if (card.circuitOutputs.empty()) {
                    Warn(f.line, name + " has no output; one was added");
                    card.circuitOutputs.push_back({ "", string(CircuitRows(card), '0') });
                }
                for (TCircuitOutput& output : card.circuitOutputs) {
                    if ((int)output.values.size() != CircuitRows(card) || output.values.find_first_not_of("01") != string::npos) {
                        Warn(f.line, name + ": output " + Quote(output.name) + " needs " + std::to_string(CircuitRows(card)) +
                            " values of 0 or 1; the others were set to 0");
                        output.values.resize(CircuitRows(card), '0');
                        for (char& value : output.values)
                            value = value == '1' ? '1' : '0';
                    }
                }
            }

            if (card.type == CardType::Predict) {
                card.traceCode.swap(card.code);        // both types write "code" lines
                const int lineCount = (int)CodeLines(card.traceCode).size();
                vector<TBreakpoint> kept;
                for (const TBreakpoint& point : card.breakpoints) {
                    const bool taken = std::any_of(kept.begin(), kept.end(), [&](const TBreakpoint& other) { return other.line == point.line; });
                    if (point.line < 0 || point.line >= lineCount || taken || (int)kept.size() >= MaxBreakpoints)
                        Warn(f.line, name + ": the stop at line " + std::to_string(point.line + 1) + " is outside the code, double or one too many; it was removed");
                    else
                        kept.push_back(point);
                }
                std::stable_sort(kept.begin(), kept.end(), [](const TBreakpoint& a, const TBreakpoint& b) { return a.line < b.line; });
                card.breakpoints = kept;
                vector<int> order;
                if (!card.runOrder.empty() && !ReadRunOrder(card.runOrder, lineCount, order))
                    Warn(f.line, name + ": run_order does not fit the code; the lines run from top to bottom");
            }

            for (TBombQuestion& question : card.bombQuestions) {
                const int count = (int)SplitOptions(question.options).size();
                if (question.correct < 0 || (question.correct > 0 && question.correct >= count)) {
                    Warn(f.line, name + ": the answer of question " + Quote(question.text) + " is not one of its options; the first one was used");
                    question.correct = 0;
                }
            }

            if (card.type == CardType::Grid) {
                if (card.gridLines.empty())
                    card.gridLines = DefaultGridLines();
                for (size_t i = 0; i < card.gridLines.size(); i++)
                    if (card.gridLines[i] == GridLine::Inside && (i == 0 || card.gridLines[i - 1] == GridLine::Blank))
                        card.gridLines[i] = GridLine::Blank;       // there is no loop above it
                const int removed = FitToGrid(card);
                if (removed > 0)
                    Warn(f.line, name + " had " + std::to_string(removed) + " gem(s) outside the grid, on the start, twice or above the limit of " +
                        std::to_string(MaxGems) + "; they were removed");
            }

            if (card.type == CardType::FillBlank) {
                const size_t count = (size_t)CountBlanks(card.code);
                if (card.blanks.size() != count) {
                    Warn(f.line, name + " has " + std::to_string(count) + " blank(s) in its code but " +
                        std::to_string(card.blanks.size()) + " 'blank' line(s)");
                    card.blanks.resize(count);
                }
            }

            if (!card.imagePath.empty()) {
                m_ImageUses.push_back({
                    f.imageLine,
                    m_Course.modules.size() - 1,
                    CurrentModule().decks.size() - 1,
                    CurrentDeck().cards.size() - 1
                });
            }
        }

        // ---- #RegisterAsset ---------------------------------------------

        void OnRegisterAsset(const Token& token) {
            if (m_Stack.empty()) {
                Error(token.line, "#RegisterAsset must be inside the Course block");
                return;
            }

            for (const TAsset& asset : m_Course.assets) {
                if (asset.path == token.text) {
                    Warn(token.line, "asset " + Quote(token.text) + " is registered more than once");
                    return;
                }
            }

            TAsset asset;
            asset.path = token.text;
            if (!token.value.empty())
                asset.data = std::make_shared<const string>(token.value);
            else
                asset.resolvedPath = Resolve(token.text);

            if (!asset.data && !m_BaseDir.empty()) {
                std::error_code ec;
                if (!std::filesystem::exists(std::filesystem::u8path(asset.resolvedPath), ec))
                    Warn(token.line, "asset file not found: " + asset.resolvedPath);
            }

            m_Course.assets.push_back(asset);
        }

        string Resolve(const string& path) const {
            const std::filesystem::path p = std::filesystem::u8path(path);
            if (m_BaseDir.empty() || p.is_absolute())
                return path;
            return (std::filesystem::u8path(m_BaseDir) / p).lexically_normal().u8string();
        }

        // ---- Properties -------------------------------------------------

        void OnProperty(const Token& token) {
            if (m_Stack.empty()) {
                Error(token.line, "property '" + token.text + "' is outside any block");
                return;
            }

            Frame& f = m_Stack.back();

            // Count and id keys work the same way for every block.
            if (f.kind != BlockKind::Card && token.text == CountKey(f.kind)) {
                ReadCount(f, token);
                return;
            }
            if (token.text == IdKey(f.kind)) {
                const int number = ReadId(f, token);
                if (f.kind == BlockKind::Card && number >= 0 && !f.skip)
                    CurrentCard().id = number;
                return;
            }

            switch (f.kind) {
            case BlockKind::Course: CourseProperty(token); break;
            case BlockKind::Module: ModuleProperty(token); break;
            case BlockKind::Deck:   DeckProperty(token); break;
            case BlockKind::Card:   CardProperty(f, token); break;
            }
        }

        void ReadCount(Frame& f, const Token& token) {
            int count;
            if (!ParseInt(token.value, count) || count < 0) {
                Error(token.line, string(CountKey(f.kind)) + " must be a whole number of 0 or more, not '" + token.value + "'");
                f.countErrorReported = true;
                return;
            }
            f.expectedChildren = count;
        }

        // Returns the number part of m1 / d2 / c3 (0 for course ids), or -1 if invalid.
        int ReadId(Frame& f, const Token& token) {
            const string& id = token.value;
            const char prefix = IdPrefix(f.kind);
            int number = 0;

            if (id.empty()) {
                Error(token.line, string(IdKey(f.kind)) + " is empty");
                return -1;
            }

            if (prefix != 0) {
                bool valid = id.size() > 1 && id[0] == prefix && ParseInt(id.substr(1), number) && number >= 0;
                for (size_t i = 1; valid && i < id.size(); i++)
                    valid = id[i] >= '0' && id[i] <= '9';

                if (!valid) {
                    Error(token.line, string(IdKey(f.kind)) + " must be '" + prefix + "' followed by a number, e.g. " +
                        prefix + "1, not '" + id + "'");
                    return -1;
                }
            }

            const auto previous = m_IdLines.find(id);
            if (previous != m_IdLines.end()) {
                Error(token.line, "id '" + id + "' is already used on line " + std::to_string(previous->second));
                return -1;
            }
            m_IdLines[id] = token.line;

            if (number >= m_MaxIdNumber)
                m_MaxIdNumber = number;

            f.hasId = true;

            switch (f.kind) {
            case BlockKind::Course: m_Course.id = id; break;
            case BlockKind::Module: CurrentModule().id = id; break;
            case BlockKind::Deck:   CurrentDeck().id = id; break;
            case BlockKind::Card:   break;   // stored as a number by the caller
            }
            return number;
        }

        void CourseProperty(const Token& token) {
            const string& key = token.text;
            const string& value = token.value;

            if (key == "category")         m_Course.category = value;
            else if (key == "level")       m_Course.level = value;
            else if (key == "author")      m_Course.author = value;
            else if (key == "description") m_Course.description = value;
            else if (key == "created")     m_Course.created = value;
            else if (key == "modified")    m_Course.modified = value;
            else if (key == "next_id") {
                int next;
                if (ParseInt(value, next) && next >= 1)
                    m_Course.nextId = next;
                else
                    Warn(token.line, "next_id must be a whole number of 1 or more; it will be worked out from the ids instead");
            }
            // Unknown keys are skipped so newer files still load.
        }

        void ModuleProperty(const Token& token) {
            if (token.text == "description")
                CurrentModule().description = token.value;
        }

        void DeckProperty(const Token& token) {
            if (token.text == "description")
                CurrentDeck().description = token.value;
            else if (token.text == "icon")
                CurrentDeck().icon = token.value;
        }

        void CardProperty(Frame& f, const Token& token) {
            if (f.skip)
                return;

            TCard& card = CurrentCard();
            const string& key = token.text;
            const string& value = token.value;

            if (key == "type") {
                if (!ParseCardType(value, card.type)) {
                    Warn(token.line, "card type '" + value + "' is not supported by this version of Fractal; card " +
                        Quote(f.title) + " was skipped");
                    f.skip = true;
                }
                f.hasType = true;
            }
            else if (key == "layout") {
                if (!ParseLayout(value, card.layout))
                    InvalidValue(token, "centered, left or wide", "centered");
            }
            else if (key == "background") {
                if (!ParseBackground(value, card.background))
                    InvalidValue(token, "warm-white, white or mint", "warm-white");
            }
            else if (key == "show_number")      ReadBool(token, card.showCardNumber);
            else if (key == "allow_navigation") ReadBool(token, card.allowNavigation);
            else if (key == "allow_multiple")   ReadBool(token, card.allowMultiple);
            else if (key == "show_explanation") ReadBool(token, card.showExplanation);
            else if (key == "shuffle")          ReadBool(token, card.shuffleOptions);
            else if (key == "allow_retry")      ReadBool(token, card.allowRetry);
            else if (key == "heading")          card.heading = value;
            else if (key == "body")             card.body = value;
            else if (key == "question")         card.question = value;
            else if (key == "explanation")      card.explanation = value;
            else if (key == "instructions")     card.instructions = value;
            else if (key == "image") {
                card.imagePath = value;
                card.showImage = !value.empty();
                f.imageLine = token.line;
            }
            else if (key == "option") {
                ReadOption(token, card);
            }
            else if (key == "item") {
                TOrderItem item;
                item.text = value;
                card.items.push_back(item);
            }
            else if (key == "code") {
                // One line of code. The | keeps the spaces in front of it.
                if (f.hasCode)
                    card.code += '\n';
                card.code += value.empty() || value[0] != '|' ? value : value.substr(1);
                f.hasCode = true;
            }
            else if (key == "blank" || key == "extra") {
                TOrderItem option;
                option.text = value;
                (key == "blank" ? card.blanks : card.extras).push_back(option);
            }
            else if (key == "grid") {
                int columns, rows;
                if (ParsePair(value, 'x', columns, rows) && columns >= MinGridColumns && columns <= MaxGridColumns &&
                    rows >= MinGridRows && rows <= MaxGridRows) {
                    card.gridColumns = columns;
                    card.gridRows = rows;
                }
                else
                    InvalidValue(token, "columns x rows, from 2 x 1 to 8 x 6", "6 x 5");
            }
            else if (key == "facing") {
                const auto word = std::find(GridFacingWords, GridFacingWords + 4, value);
                if (word != GridFacingWords + 4)
                    card.facing = (int)(word - GridFacingWords);
                else
                    InvalidValue(token, "right, down, left or up", "right");
            }
            else if (key == "line") {
                if (value != "blank" && value != "while" && value != "inside")
                    Warn(token.line, "line must be blank, while or inside, not '" + value + "'; it was skipped");
                else if (value != "while" && BlankCount(card) >= MaxGridBlanks)
                    Warn(token.line, "a program can have " + std::to_string(MaxGridBlanks) + " empty lines; this one was skipped");
                else
                    card.gridLines.push_back(value == "blank" ? GridLine::Blank : value == "while" ? GridLine::While : GridLine::Inside);
            }
            else if (key == "character") {
                const auto word = std::find(GridCharacterWords, GridCharacterWords + GridCharacterCount, value);
                if (word != GridCharacterWords + GridCharacterCount)
                    card.character = (int)(word - GridCharacterWords);
                else
                    InvalidValue(token, "fox, robot or frog", "fox");
            }
            else if (key == "start" || key == "gem") {
                // Written from 1, as people count
                TGridCell cell;
                if (!ParsePair(value, ',', cell.x, cell.y)) {
                    Warn(token.line, key + " must look like 'column, row', e.g. '1, 5'; this line was skipped");
                }
                else {
                    cell.x--;
                    cell.y--;
                    if (key == "start") card.start = cell;
                    else                card.gems.push_back(cell);
                }
            }
            else if (key == "seconds") {
                int seconds;
                if (ParseInt(value, seconds) && seconds >= MinBombSeconds && seconds <= MaxBombSeconds)
                    card.bombSeconds = seconds;
                else
                    InvalidValue(token, "a whole number from 5 to 600", "30");
            }
            else if (key == "ask") {
                TBombQuestion question;
                question.text = value;
                card.bombQuestions.push_back(question);
            }
            else if (key == "options" || key == "answer") {
                // They belong to the question above them.
                int answer;
                if (card.bombQuestions.empty())
                    Warn(token.line, key + " must come after an 'ask' line; this line was skipped");
                else if (key == "options")
                    card.bombQuestions.back().options = value;
                else if (ParseInt(value, answer))
                    card.bombQuestions.back().correct = answer - 1;      // written from 1
                else
                    InvalidValue(token, "the number of the right option", "1");
            }
            else if (key == "run_order")        card.runOrder = value;
            else if (key == "stop") {
                ReadStop(token, card);
            }
            else if (key == "expect") {
                if (card.breakpoints.empty())
                    Warn(token.line, "expect must come after a 'stop' line; this line was skipped");
                else
                    card.breakpoints.back().answers.push_back(value);
            }
            else if (key == "input") {
                if ((int)card.circuitInputs.size() < MaxCircuitInputs)
                    card.circuitInputs.push_back(value);
                else
                    Warn(token.line, "a circuit can have " + std::to_string(MaxCircuitInputs) + " inputs; this one was skipped");
            }
            else if (key == "output") {
                // output = 0001 | Q
                const size_t bar = value.find('|');
                if ((int)card.circuitOutputs.size() < MaxCircuitOutputs)
                    card.circuitOutputs.push_back({ bar == string::npos ? "" : Trim(value.substr(bar + 1)), Trim(value.substr(0, bar)) });
                else
                    Warn(token.line, "a circuit can have " + std::to_string(MaxCircuitOutputs) + " outputs; this one was skipped");
            }
            // Unknown keys are skipped.
        }

        // stop = 3 | value | sum      or      stop = 5 | output
        void ReadStop(const Token& token, TCard& card) {
            const size_t first = token.value.find('|');
            const size_t second = first == string::npos ? first : token.value.find('|', first + 1);
            TBreakpoint point;
            int line;
            const string ask = first == string::npos ? "" : Trim(token.value.substr(first + 1, second == string::npos ? second : second - first - 1));
            if (!ParseInt(Trim(token.value.substr(0, first)), line) || (ask != "output" && ask != "value")) {
                // Kept outside the code, so that its 'expect' lines go with it
                Warn(token.line, "stop must look like '3 | value | sum' or '5 | output'");
                line = 0;
            }
            point.line = line - 1;
            point.output = ask == "output";
            if (second != string::npos)
                point.variable = Trim(token.value.substr(second + 1));
            card.breakpoints.push_back(point);
        }

        // option = correct | answer text
        void ReadOption(const Token& token, TCard& card) {
            const size_t bar = token.value.find('|');
            if (bar == string::npos) {
                Warn(token.line, "option must look like 'correct | text' or 'wrong | text'; this option was skipped");
                return;
            }

            const string flag = Trim(token.value.substr(0, bar));
            TAnswerOption option;
            option.text = Trim(token.value.substr(bar + 1));

            if (flag == "correct")
                option.correct = true;
            else if (flag != "wrong")
                Warn(token.line, "option must start with 'correct' or 'wrong', not '" + flag + "'; treated as wrong");

            card.options.push_back(option);
        }

        void ReadBool(const Token& token, bool& out) {
            bool value;
            if (ParseBool(token.value, value))
                out = value;
            else
                InvalidValue(token, "true or false", out ? "true" : "false");
        }

        void InvalidValue(const Token& token, const string& expected, const string& used) {
            Warn(token.line, token.text + " must be " + expected + ", not '" + token.value + "'; using " + used);
        }

        // ---- After the whole file ---------------------------------------

        void Finish() {
            // Cards may only use images registered somewhere in the course.
            for (const ImageUse& use : m_ImageUses) {
                TCard& card = m_Course.modules[use.module].decks[use.deck].cards[use.card];

                bool registered = false;
                for (const TAsset& asset : m_Course.assets)
                    registered = registered || asset.path == card.imagePath;

                if (!registered) {
                    Warn(use.line, "image " + Quote(card.imagePath) + " is not registered with #RegisterAsset; it was removed from card " +
                        Quote(card.title));
                    card.imagePath.clear();
                    card.showImage = false;
                }
            }

            // next_id must be above every id in the file.
            int next = m_Course.nextId;
            if (next <= m_MaxIdNumber)
                next = m_MaxIdNumber + 1;

            // Answer options and ordering items are not saved with ids. They are numbered
            // from a separate high range, so they never clash with saved ids and loading a
            // file never moves next_id (saving it again gives the same file).
            int optionId = OptionIdBase;
            for (TModule& module : m_Course.modules) {
                for (TDeck& deck : module.decks) {
                    for (TCard& card : deck.cards) {
                        for (TAnswerOption& option : card.options) option.id = optionId++;
                        for (TOrderItem& item : card.items)        item.id = optionId++;
                        for (TOrderItem& item : card.blanks)       item.id = optionId++;
                        for (TOrderItem& item : card.extras)       item.id = optionId++;
                        for (TBombQuestion& question : card.bombQuestions) question.id = optionId++;
                        for (TBreakpoint& point : card.breakpoints) point.id = optionId++;
                    }
                }
            }

            m_Course.nextId = next;
        }

        // ---- Helpers ----------------------------------------------------

        void Push(BlockKind kind, const Token& token) {
            Frame frame;
            frame.kind = kind;
            frame.title = token.text;
            frame.line = token.line;
            m_Stack.push_back(frame);
        }

        // Only the most recently opened module / deck / card can be open,
        // so the current one is always the last in its list.
        TModule& CurrentModule() { return m_Course.modules.back(); }
        TDeck& CurrentDeck() { return CurrentModule().decks.back(); }
        TCard& CurrentCard() { return CurrentDeck().cards.back(); }

        void Error(int line, const string& text) { m_Errors.push_back({ line, text }); }
        void Warn(int line, const string& text) { m_Warnings.push_back({ line, text }); }

        // A structural error: the rest of the file can't be read reliably.
        void Stop(int line, const string& text) {
            Error(line, text);
            m_Stopped = true;
        }

        const string m_BaseDir;
        TCourse& m_Course;
        vector<ParseMessage>& m_Errors;
        vector<ParseMessage>& m_Warnings;

        vector<Frame> m_Stack;
        std::map<string, int> m_IdLines;   // id -> line it was first used on
        vector<ImageUse> m_ImageUses;
        int m_MaxIdNumber = 0;
        bool m_SawCourse = false;
        bool m_Stopped = false;
    };
}

bool InterpretCourse(
    const vector<Token>& tokens,
    const string& baseDir,
    TCourse& course,
    vector<ParseMessage>& errors,
    vector<ParseMessage>& warnings)
{
    Interpreter interpreter(baseDir, course, errors, warnings);
    return interpreter.Run(tokens);
}
