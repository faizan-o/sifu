/* CourseTokenizer.cpp */

#include "CourseTokenizer.h"

#include <cctype>

using std::string;
using std::vector;

namespace {

    const char* const Whitespace = " \t\r\n";

    string Trim(const string& s) {
        const size_t begin = s.find_first_not_of(Whitespace);
        if (begin == string::npos)
            return "";
        const size_t end = s.find_last_not_of(Whitespace);
        return s.substr(begin, end - begin + 1);
    }

    bool StartsWith(const string& s, const string& prefix) {
        return s.compare(0, prefix.size(), prefix) == 0;
    }

    void SkipSpaces(const string& s, size_t& pos) {
        while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t'))
            pos++;
    }

    // Reads a run of letters, e.g. "Begin" or "Deck".
    string ReadWord(const string& s, size_t& pos) {
        const size_t start = pos;
        while (pos < s.size() && std::isalpha(static_cast<unsigned char>(s[pos])))
            pos++;
        return s.substr(start, pos - start);
    }

    // Reads "text in quotes". Inside the quotes \" is a quote and \\ a backslash.
    bool ReadQuoted(const string& s, size_t& pos, string& out, string& error) {
        if (pos >= s.size() || s[pos] != '"') {
            error = "expected text in double quotes";
            return false;
        }
        pos++;

        while (pos < s.size()) {
            const char c = s[pos];

            if (c == '\\' && pos + 1 < s.size() && (s[pos + 1] == '"' || s[pos + 1] == '\\')) {
                out += s[pos + 1];
                pos += 2;
                continue;
            }

            if (c == '"') {
                pos++;
                return true;
            }

            out += c;
            pos++;
        }

        error = "missing closing quote";
        return false;
    }

    // Decodes \n and \\ in property values. Any other backslash is kept as written.
    string Unescape(const string& s) {
        string out;
        out.reserve(s.size());

        for (size_t i = 0; i < s.size(); i++) {
            if (s[i] == '\\' && i + 1 < s.size()) {
                if (s[i + 1] == 'n')  { out += '\n'; i++; continue; }
                if (s[i + 1] == '\\') { out += '\\'; i++; continue; }
            }
            out += s[i];
        }
        return out;
    }

    bool IsKeyChar(char c) {
        return std::islower(static_cast<unsigned char>(c)) || std::isdigit(static_cast<unsigned char>(c)) || c == '_';
    }

    // "Fractal 1" -> version 1
    bool ParseHeader(const string& line, int& version) {
        const string magic = "Fractal";
        if (!StartsWith(line, magic))
            return false;

        size_t pos = magic.size();
        if (pos >= line.size() || (line[pos] != ' ' && line[pos] != '\t'))
            return false;
        SkipSpaces(line, pos);

        const size_t digitsStart = pos;
        while (pos < line.size() && std::isdigit(static_cast<unsigned char>(line[pos])))
            pos++;

        if (pos == digitsStart || pos - digitsStart > 6)
            return false;

        version = std::stoi(line.substr(digitsStart, pos - digitsStart));

        SkipSpaces(line, pos);
        return pos == line.size();
    }

    class LineTokenizer {
    public:
        LineTokenizer(vector<Token>& tokens, vector<ParseMessage>& errors)
            : m_Tokens(tokens), m_Errors(errors) {}

        void Directive(const string& line, int lineNumber) {
            size_t pos = 1;   // after '#'
            const string directive = ReadWord(line, pos);

            if (directive == "Begin")              Begin(line, pos, lineNumber);
            else if (directive == "End")           End(line, pos, lineNumber);
            else if (directive == "RegisterAsset") RegisterAsset(line, pos, lineNumber);
            else {
                Error(lineNumber, "unknown directive '#" + directive +
                    "'. Expected #Begin, #End or #RegisterAsset");
            }
        }

        void Property(const string& line, int lineNumber) {
            const size_t eq = line.find('=');
            if (eq == string::npos) {
                Error(lineNumber, "expected 'key = value', #Begin, #End or #RegisterAsset");
                return;
            }

            const string key = Trim(line.substr(0, eq));
            if (key.empty()) {
                Error(lineNumber, "missing property name before '='");
                return;
            }

            for (char c : key) {
                if (!IsKeyChar(c)) {
                    Error(lineNumber, "invalid property name '" + key +
                        "'. Use lowercase letters, digits and underscores");
                    return;
                }
            }

            Token token;
            token.type = TokenType::Property;
            token.line = lineNumber;
            token.text = key;
            token.value = Unescape(Trim(line.substr(eq + 1)));
            m_Tokens.push_back(token);
        }

    private:
        void Begin(const string& line, size_t pos, int lineNumber) {
            SkipSpaces(line, pos);
            const string kind = ReadWord(line, pos);
            if (kind.empty()) {
                Error(lineNumber, "#Begin needs a block kind, e.g. #Begin Deck \"Introduction\"");
                return;
            }

            SkipSpaces(line, pos);
            string title, error;
            if (!ReadQuoted(line, pos, title, error)) {
                Error(lineNumber, "#Begin " + kind + ": " + error + ", e.g. #Begin " + kind + " \"Title\"");
                return;
            }

            if (!AtEnd(line, pos, lineNumber, "the title"))
                return;

            Token token;
            token.type = TokenType::Begin;
            token.line = lineNumber;
            token.kind = kind;
            token.text = title;
            m_Tokens.push_back(token);
        }

        void End(const string& line, size_t pos, int lineNumber) {
            SkipSpaces(line, pos);
            const string kind = ReadWord(line, pos);
            if (kind.empty()) {
                Error(lineNumber, "#End needs a block kind, e.g. #End Deck");
                return;
            }

            if (!AtEnd(line, pos, lineNumber, "#End " + kind))
                return;

            Token token;
            token.type = TokenType::End;
            token.line = lineNumber;
            token.kind = kind;
            m_Tokens.push_back(token);
        }

        void RegisterAsset(const string& line, size_t pos, int lineNumber) {
            SkipSpaces(line, pos);
            string path, error;
            if (!ReadQuoted(line, pos, path, error)) {
                Error(lineNumber, "#RegisterAsset: " + error + ", e.g. #RegisterAsset \"images/box.png\"");
                return;
            }

            if (Trim(path).empty()) {
                Error(lineNumber, "#RegisterAsset path is empty");
                return;
            }

            // = and the image itself. Without it, the path is a separate file.
            string data;
            SkipSpaces(line, pos);
            if (pos < line.size() && line[pos] == '=') {
                data = Trim(line.substr(pos + 1));
                if (data.empty()) {
                    Error(lineNumber, "#RegisterAsset \"" + path + "\" has no image data after '='");
                    return;
                }
            }
            else if (!AtEnd(line, pos, lineNumber, "the path")) {
                return;
            }

            Token token;
            token.type = TokenType::RegisterAsset;
            token.line = lineNumber;
            token.text = path;
            token.value = std::move(data);
            m_Tokens.push_back(token);
        }

        // Nothing but spaces may follow a directive.
        bool AtEnd(const string& line, size_t pos, int lineNumber, const string& after) {
            SkipSpaces(line, pos);
            if (pos == line.size())
                return true;

            Error(lineNumber, "unexpected text after " + after + ": '" + line.substr(pos) + "'");
            return false;
        }

        void Error(int lineNumber, const string& text) {
            m_Errors.push_back({ lineNumber, text });
        }

        vector<Token>& m_Tokens;
        vector<ParseMessage>& m_Errors;
    };
}

vector<Token> TokenizeCourse(const string& source, vector<ParseMessage>& errors) {
    vector<Token> tokens;
    LineTokenizer tokenizer(tokens, errors);

    // Skip a UTF-8 byte order mark if an editor added one.
    size_t start = StartsWith(source, "\xEF\xBB\xBF") ? 3 : 0;
    int lineNumber = 0;

    while (start <= source.size()) {
        size_t end = source.find('\n', start);
        if (end == string::npos)
            end = source.size();

        const string line = Trim(source.substr(start, end - start));
        lineNumber++;
        start = end + 1;

        if (lineNumber == 1) {
            Token header;
            header.type = TokenType::Header;
            header.line = 1;

            if (!ParseHeader(line, header.version)) {
                errors.push_back({ 1, "not a Fractal course file: line 1 must be 'Fractal <version>', e.g. 'Fractal 1'" });
                return tokens;
            }

            tokens.push_back(header);
            continue;
        }

        if (line.empty() || StartsWith(line, "//"))
            continue;

        if (line[0] == '#')
            tokenizer.Directive(line, lineNumber);
        else
            tokenizer.Property(line, lineNumber);
    }

    return tokens;
}
