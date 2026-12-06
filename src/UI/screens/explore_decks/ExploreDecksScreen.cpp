#include "ExploreDecksScreen.h"
#include "../BasicScreen.h"
#include <imgui.h>
#include <string>
#include <vector>

namespace {
const ImVec4 kTeal   = ImVec4(0.231f, 0.502f, 0.439f, 1.0f);
const ImVec4 kInk    = ImVec4(0.12f, 0.23f, 0.20f, 1.0f);
const ImVec4 kGray   = ImVec4(0.42f, 0.48f, 0.46f, 1.0f);
const ImVec4 kWhite  = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
const ImVec4 kMint   = ImVec4(0.89f, 0.94f, 0.92f, 1.0f);
const ImVec4 kCream  = ImVec4(0.99f, 0.93f, 0.80f, 1.0f);
const ImVec4 kField  = ImVec4(0.95f, 0.95f, 0.93f, 1.0f);
const ImVec4 kTrack  = ImVec4(0.90f, 0.91f, 0.89f, 1.0f);
const ImVec4 kBorder = ImVec4(0.88f, 0.90f, 0.87f, 1.0f);

ImU32 Col(ImVec4 c) { return ImGui::ColorConvertFloat4ToU32(c); }

void ExBox(float x, float y, float w, float h, ImVec4 c, float r,
           bool border = false, ImDrawFlags flags = ImDrawFlags_None) {
    ImDrawList* d = ImGui::GetWindowDrawList();
    d->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), Col(c), r, flags);
    if (border) {
        d->AddRect(ImVec2(x, y), ImVec2(x + w, y + h), Col(kBorder), r, flags);
    }
}

void ExLabel(const char* t, float x, float y, float scale, ImVec4 col) {
    ImGui::SetCursorPos(ImVec2(x, y));
    ImGui::PushStyleColor(ImGuiCol_Text, col);
    ImGui::SetWindowFontScale(scale);
    ImGui::TextUnformatted(t);
    ImGui::SetWindowFontScale(1.0f);
    ImGui::PopStyleColor();
}

void ExLabelCentered(const char* t, float bx, float by, float bw, float bh,
                     float scale, ImVec4 col) {
    ImGui::SetWindowFontScale(scale);
    ImVec2 sz = ImGui::CalcTextSize(t);
    ImGui::SetWindowFontScale(1.0f);
    ExLabel(t, bx + (bw - sz.x) * 0.5f, by + (bh - sz.y) * 0.5f, scale, col);
}

bool ExButton(const char* label, float x, float y, float w, float h,
              ImVec4 bg, ImVec4 txt, float scale, float round) {
    ImGui::SetCursorPos(ImVec2(x, y));
    ImGui::PushStyleColor(ImGuiCol_Button, bg);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, bg);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, bg);
    ImGui::PushStyleColor(ImGuiCol_Text, txt);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, round);
    ImGui::SetWindowFontScale(scale);
    bool clicked = ImGui::Button(label, ImVec2(w, h));
    ImGui::SetWindowFontScale(1.0f);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(4);
    return clicked;
}

// One deck = one bundle of data. The backend will fill these later.
struct ExploreDeck {
    std::string tag;
    std::string title;
    std::string desc;
    int cards;
    int minutes;
    float progress;                    // 0.0 = not started, 1.0 = finished
    std::string symbol;
    bool warm;
    bool builtIn;                      // true = ships with the app
    std::vector<std::string> lessons;  // keep to 6 lines or fewer
};

// Decks that come with the app (based on the course outline).
std::vector<ExploreDeck> GetBuiltInDecks() {
    return {
        {"Basics", "C++ Foundations", "Your first steps in programming.", 12, 25, 0.0f, "int", false, true,
            {"What is programming?", "Setting up an IDE", "Structure of a C++ program",
             "Variables", "Data types", "Input and output (cin, cout)"}},
        {"Logic", "Operators & Algorithms", "Calculate, then plan your solution.", 14, 30, 0.0f, "+ %", true, true,
            {"Arithmetic operators and modulo", "Expressions and precedence", "What is an algorithm?",
             "Flowcharts", "Pseudocode"}},
        {"Control", "Decision Making", "Teach your program to choose.", 12, 25, 0.0f, "if", false, true,
            {"Control structures", "if and else", "else if ladders", "The switch statement",
             "The ternary operator"}},
        {"Control", "Loops", "Repeat work without repeating code.", 14, 30, 0.0f, "for", true, true,
            {"Repetition structures", "for, while and do-while", "Nested loops",
             "break and continue", "Printing patterns"}},
        {"Functions", "Functions", "Break big problems into small parts.", 12, 25, 0.0f, "f()", false, true,
            {"Why use functions?", "Library vs user-defined", "Definitions and use",
             "Function prototypes", "Scope of variables", "Function calls"}},
        {"Data", "Arrays & Recursion", "Store lists and solve by repeating.", 16, 40, 0.0f, "[ ]", true, true,
            {"Arrays", "Searching", "Sorting", "Recursion", "Multidimensional arrays",
             "Matrix algebra with 2D arrays"}},
        {"Data", "Strings & Enums", "Work with text and named values.", 10, 20, 0.0f, "abc", false, true,
            {"Character arrays", "Strings", "Text processing with libraries", "Enums"}},
        {"Memory", "Pointers & Memory", "See how your program uses memory.", 14, 35, 0.0f, "*p", true, true,
            {"Introduction to pointers", "Definitions, initialization, operators", "Pointer arithmetic",
             "Dynamic memory allocation", "Pointers and arrays"}},
        {"Files", "Structures & Files", "Group data, then save and load it.", 12, 30, 0.0f, "{ }", false, true,
            {"Structures (part 1)", "Structures (part 2)", "Basic file handling",
             "Reading from a file", "Writing to a file"}},
    };
}

// Decks made in Design Mode. EMPTY for now. The backend will load saved decks here.
std::vector<ExploreDeck> GetUserDecks() {
    return {};
}

std::vector<ExploreDeck> GetDecks() {
    std::vector<ExploreDeck> all = GetBuiltInDecks();
    std::vector<ExploreDeck> mine = GetUserDecks();
    all.insert(all.end(), mine.begin(), mine.end());
    return all;
}

// Screen state lives in our own variables (immediate-mode UI forgets everything each frame).
int g_selectedDeck = -1;  // which deck is open (-1 = none)
int g_page = 0;           // which page of cards is shown

bool DrawDeckCard(const ExploreDeck& d, int index, float cx, float cy,
                  float sx, float sy, float s) {
    const float cw = 287 * sx;
    const float ch = 236 * sy;
    const float bandH = 86 * sy;

    ExBox(cx, cy, cw, ch, kWhite, 8 * s, true);
    ExBox(cx, cy, cw, bandH, d.warm ? kCream : kMint, 8 * s, false,
          ImDrawFlags_RoundCornersTop);
    ExLabelCentered(d.symbol.c_str(), cx, cy, cw, bandH, 1.8f * s, kTeal);
    ExLabel(d.builtIn ? "Built-in" : "By you", cx + cw - 62 * sx, cy + 8 * sy, 0.55f * s, kGray);

    ExBox(cx + 13 * sx, cy + 102 * sy, 62 * sx, 17 * sy, kMint, 4 * s);
    ExLabelCentered(d.tag.c_str(), cx + 13 * sx, cy + 102 * sy, 62 * sx, 17 * sy, 0.55f * s, kTeal);
    std::string meta = std::to_string(d.cards) + " cards - " + std::to_string(d.minutes) + " min";
    ExLabel(meta.c_str(), cx + 88 * sx, cy + 103 * sy, 0.55f * s, kGray);

    ExLabel(d.title.c_str(), cx + 13 * sx, cy + 128 * sy, 0.95f * s, kInk);
    ExLabel(d.desc.c_str(), cx + 13 * sx, cy + 156 * sy, 0.6f * s, kGray);

    ExBox(cx + 13 * sx, cy + 182 * sy, 262 * sx, 4 * sy, kTrack, 2 * s);
    if (d.progress > 0.0f) {
        ExBox(cx + 13 * sx, cy + 182 * sy, 262 * sx * d.progress, 4 * sy, kTeal, 2 * s);
    }

    std::string label = d.progress > 0.0f
        ? "Continue - " + std::to_string(static_cast<int>(d.progress * 100)) + "%"
        : std::string("Start studying");
    std::string id = label + "##deck" + std::to_string(index);
    return ExButton(id.c_str(), cx + 13 * sx, cy + 197 * sy, 262 * sx, 33 * sy,
                    kTeal, kWhite, 0.7f * s, 5 * s);
}

// Detail view. Returns 1 for Back, 2 for Start, 0 for nothing.
int DrawDeckDetail(const ExploreDeck& d, float sx, float sy, float s) {
    const float x = 208 * sx;
    const float y = 223 * sy;
    const float w = 897 * sx;
    const float h = 500 * sy;
    int action = 0;

    ExBox(x, y, w, h, kWhite, 12 * s, true);
    ExBox(x, y, w, 110 * sy, d.warm ? kCream : kMint, 12 * s, false, ImDrawFlags_RoundCornersTop);
    ExLabelCentered(d.symbol.c_str(), x, y, w, 110 * sy, 2.6f * s, kTeal);

    ExLabel(d.title.c_str(), x + 30 * sx, y + 128 * sy, 1.6f * s, kInk);
    std::string meta = d.tag + "  |  " + std::to_string(d.cards) + " cards  |  " +
                       std::to_string(d.minutes) + " min  |  " +
                       (d.builtIn ? "Built-in" : "By you");
    ExLabel(meta.c_str(), x + 30 * sx, y + 168 * sy, 0.75f * s, kTeal);
    ExLabel(d.desc.c_str(), x + 30 * sx, y + 195 * sy, 0.85f * s, kGray);

    ExLabel("What you will learn", x + 30 * sx, y + 245 * sy, 1.0f * s, kInk);
    for (size_t i = 0; i < d.lessons.size() && i < 6; i++) {
        std::string line = "- " + d.lessons[i];
        ExLabel(line.c_str(), x + 30 * sx, y + (280 + 26 * static_cast<float>(i)) * sy,
                0.8f * s, kInk);
    }

    if (ExButton("Back to explore##back", x + 30 * sx, y + 445 * sy, 190 * sx, 36 * sy,
                 kMint, kTeal, 0.8f * s, 6 * s)) {
        action = 1;
    }
    if (ExButton("Start studying##start", x + 235 * sx, y + 445 * sy, 190 * sx, 36 * sy,
                 kTeal, kWhite, 0.8f * s, 6 * s)) {
        action = 2;  // Study Mode will be connected here later
    }
    return action;
}
}

void ExploreDecksScreen(GLFWwindow* window) {
    BasicScreen("ExploreDecks", window);

    ImVec2 win = ImGui::GetWindowSize();
    const float sx = win.x / 1136.0f;
    const float sy = win.y / 789.0f;
    float s = sx < sy ? sx : sy;
    if (s < 0.6f) s = 0.6f;
    if (s > 2.0f) s = 2.0f;

    ImGui::PushStyleColor(ImGuiCol_Text, kInk);

    // ---------- Top bar (sidebar area stays empty) ----------
    ExBox(177 * sx, 0, win.x - 177 * sx, 60 * sy, kWhite, 0);
    ExBox(202 * sx, 15 * sy, 395 * sx, 31 * sy, kField, 6 * s);
    ExLabel("Search decks, cards, concepts...", 228 * sx, 23 * sy, 0.7f * s, kGray);
    ExLabel("Saved locally - Synced", 820 * sx, 23 * sy, 0.7f * s, kTeal);
    ExButton("+ New deck", 979 * sx, 15 * sy, 126 * sx, 31 * sy, kTeal, kWhite, 0.75f * s, 6 * s);

    // ---------- Title row ----------
    ExLabel("Explore programming decks", 208 * sx, 86 * sy, 1.7f * s, kInk);
    ExLabel("Ready-made lessons to build your logic, one concept at a time.",
            208 * sx, 124 * sy, 0.75f * s, kGray);
    ExButton("Import deck", 971 * sx, 88 * sy, 134 * sx, 33 * sy, kWhite, kInk, 0.75f * s, 6 * s);

    // ---------- Filter row ----------
    ExBox(208 * sx, 162 * sy, 347 * sx, 34 * sy, kWhite, 6 * s, true);
    ExLabel("Search lessons, subjects, or concepts...", 225 * sx, 171 * sy, 0.7f * s, kGray);
    ExButton("All subjects", 571 * sx, 162 * sy, 140 * sx, 34 * sy, kWhite, kInk, 0.7f * s, 6 * s);
    ExButton("Any difficulty", 724 * sx, 162 * sy, 140 * sx, 34 * sy, kWhite, kInk, 0.7f * s, 6 * s);
    ExButton("Recommended", 877 * sx, 162 * sy, 228 * sx, 34 * sy, kWhite, kInk, 0.7f * s, 6 * s);

    // ---------- Paging maths ----------
    std::vector<ExploreDeck> decks = GetDecks();
    const int total = static_cast<int>(decks.size());
    const int pageSize = 6;
    int pages = (total + pageSize - 1) / pageSize;
    if (pages < 1) pages = 1;
    if (g_page >= pages) g_page = pages - 1;
    if (g_page < 0) g_page = 0;
    const int start = g_page * pageSize;
    int shown = total - start;
    if (shown > pageSize) shown = pageSize;
    if (shown < 0) shown = 0;
    if (g_selectedDeck >= total) g_selectedDeck = -1;

    // ---------- Cards, or the detail view of the selected deck ----------
    if (g_selectedDeck >= 0) {
        int action = DrawDeckDetail(decks[g_selectedDeck], sx, sy, s);
        if (action == 1) g_selectedDeck = -1;
    } else if (decks.empty()) {
        ExBox(208 * sx, 223 * sy, 897 * sx, 300 * sy, kWhite, 12 * s, true);
        ExLabelCentered("No decks yet", 208 * sx, 300 * sy, 897 * sx, 40 * sy, 1.5f * s, kInk);
        ExLabelCentered("Decks made in Design Mode will show up here.",
                        208 * sx, 345 * sy, 897 * sx, 30 * sy, 0.8f * s, kGray);
    } else {
        const float colX[3] = {208.0f, 513.0f, 818.0f};
        const float rowY[2] = {223.0f, 481.0f};
        for (int k = 0; k < shown; k++) {
            const int i = start + k;
            if (DrawDeckCard(decks[i], i, colX[k % 3] * sx, rowY[k / 3] * sy, sx, sy, s)) {
                g_selectedDeck = i;
            }
        }
    }

    // ---------- Footer with paging ----------
    if (total > 0) {
        std::string count = "Showing " + std::to_string(start + 1) + "-" +
                            std::to_string(start + shown) + " of " + std::to_string(total) + " decks";
        ExLabel(count.c_str(), 208 * sx, 752 * sy, 0.65f * s, kGray);
    }
    if (g_selectedDeck < 0 && pages > 1) {
        std::string pageText = "Page " + std::to_string(g_page + 1) + " of " + std::to_string(pages);
        ExLabel(pageText.c_str(), 830 * sx, 752 * sy, 0.65f * s, kGray);
        if (ExButton("Prev##page", 945 * sx, 744 * sy, 70 * sx, 26 * sy, kWhite, kInk, 0.65f * s, 5 * s)) {
            if (g_page > 0) g_page--;
        }
        if (ExButton("Next##page", 1030 * sx, 744 * sy, 70 * sx, 26 * sy, kWhite, kInk, 0.65f * s, 5 * s)) {
            if (g_page < pages - 1) g_page++;
        }
    }

    ImGui::PopStyleColor();
    EndBasicScreen();
}