/* CourseTokenizer.h
 *
 * First stage of reading a Fractal course file: turns the text into tokens,
 * one per meaningful line. Blank lines and // comments produce no token.
 *
 *   Fractal 1                          -> Header         (version = 1)
 *   #Begin Deck "Introduction"         -> Begin          (kind = "Deck", text = "Introduction")
 *   #End Deck                          -> End            (kind = "Deck")
 *   #RegisterAsset "images/box.png"    -> RegisterAsset  (text = "images/box.png")
 *   #RegisterAsset "box.png" = iVBO... -> the same, with the image in value
 *   num_cards = 5                      -> Property       (text = "num_cards", value = "5")
 *
 * The tokenizer only checks the shape of each line. Whether blocks nest
 * correctly and values make sense is checked by the interpreter.
 */
#pragma once

#include <string>
#include <vector>

struct ParseMessage {
    int line = 0;          // 1-based line number, 0 when not tied to a line
    std::string text;
};

enum class TokenType {
    Header,
    Begin,
    End,
    RegisterAsset,
    Property
};

struct Token {
    TokenType type = TokenType::Property;
    int line = 0;
    std::string kind;      // Begin / End: block kind as written ("Course", "Module", ...)
    std::string text;      // Begin: title, RegisterAsset: path, Property: key
    std::string value;     // Property: value with escapes (\n, \\) already decoded. RegisterAsset: base64 image
    int version = 0;       // Header: format version
};

// Every syntax error is added to `errors` and that line is skipped, so all
// syntax errors in a file are reported at once. If line 1 is not a valid
// "Fractal <version>" header, tokenizing stops right there.
std::vector<Token> TokenizeCourse(const std::string& source, std::vector<ParseMessage>& errors);
