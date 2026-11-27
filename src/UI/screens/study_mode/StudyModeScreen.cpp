#include "StudyModeScreen.h"
#include "../BasicScreen.h"
#include <imgui.h>
#include <string>
#include <vector>

namespace {
const ImVec4 kTeal   = ImVec4(0.231f, 0.502f, 0.439f, 1.0f);
const ImVec4 kInk    = ImVec4(0.12f, 0.23f, 0.20f, 1.0f);
const ImVec4 kSide   = ImVec4(0.125f, 0.227f, 0.204f, 1.0f);
const ImVec4 kGray   = ImVec4(0.42f, 0.48f, 0.46f, 1.0f);
const ImVec4 kSoft   = ImVec4(0.80f, 0.88f, 0.85f, 1.0f);
const ImVec4 kWhite  = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
const ImVec4 kMint   = ImVec4(0.89f, 0.94f, 0.92f, 1.0f);
const ImVec4 kCream  = ImVec4(0.99f, 0.93f, 0.80f, 1.0f);
const ImVec4 kField  = ImVec4(0.95f, 0.95f, 0.93f, 1.0f);
const ImVec4 kTrack  = ImVec4(0.90f, 0.91f, 0.89f, 1.0f);
const ImVec4 kAmber  = ImVec4(0.91f, 0.64f, 0.22f, 1.0f);
const ImVec4 kBorder = ImVec4(0.88f, 0.90f, 0.87f, 1.0f);
const ImVec4 kClear  = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);

ImU32 Col(ImVec4 c) { return ImGui::ColorConvertFloat4ToU32(c); }

void StBox(float x, float y, float w, float h, ImVec4 c, float r,
           bool border = false, ImDrawFlags flags = ImDrawFlags_None) {
    ImDrawList* d = ImGui::GetWindowDrawList();
    d->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), Col(c), r, flags);
    if (border) {
        d->AddRect(ImVec2(x, y), ImVec2(x + w, y + h), Col(kBorder), r, flags);
    }
}

void StLabel(const char* t, float x, float y, float scale, ImVec4 col) {
    ImGui::SetCursorPos(ImVec2(x, y));
    ImGui::PushStyleColor(ImGuiCol_Text, col);
    ImGui::SetWindowFontScale(scale);
    ImGui::TextUnformatted(t);
    ImGui::SetWindowFontScale(1.0f);
    ImGui::PopStyleColor();
}

void StLabelRight(const char* t, float rightX, float y, float scale, ImVec4 col) {
    ImGui::SetWindowFontScale(scale);
    float w = ImGui::CalcTextSize(t).x;
    ImGui::SetWindowFontScale(1.0f);
    StLabel(t, rightX - w, y, scale, col);
}

void StCenter(const char* t, float bx, float by, float bw, float bh,
              float scale, ImVec4 col) {
    ImGui::SetWindowFontScale(scale);
    ImVec2 sz = ImGui::CalcTextSize(t);
    ImGui::SetWindowFontScale(1.0f);
    StLabel(t, bx + (bw - sz.x) * 0.5f, by + (bh - sz.y) * 0.5f, scale, col);
}

bool StButton(const char* label, float x, float y, float w, float h,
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

// ---------------------------------------------------------------
// Data bundles. TEMPORARY sample values: the backend will fill these later.
// ---------------------------------------------------------------
struct StudyDeck {
    std::string tag;
    std::string title;
    std::string desc;
    int cards;
    int minutes;
    float progress;     // 0.0 = not started, 1.0 = finished
    std::string symbol;
    bool warm;
};

struct StudyStats {
    int lessonsCompleted;
    int averageScore;    // percent
    int overallProgress; // percent
    int streakDays;
    int daysDoneThisWeek;
};

StudyDeck GetCurrentDeck() {
    return {"Control", "Decision Making", "Check your understanding", 12, 25, 0.68f, "if", false};
}
int GetCurrentCard() { return 8; }

StudyStats GetStats() { return {128, 86, 72, 12, 6}; }

std::vector<StudyDeck> GetKeepExploring() {
    return {
        {"Control", "Loops", "Repeat work without repeating code.", 14, 30, 0.42f, "for", true},
        {"Basics", "C++ Foundations", "Your first steps in programming.", 12, 25, 0.91f, "int", false},
        {"Memory", "Pointers & Memory", "See how your program uses memory.", 14, 35, 0.0f, "*p", true},
    };
}

std::vector<std::string> GetRecentlyCompleted() {
    return {"If and Else Check - 100%", "Truth Tables - 90%", "Variables Quiz - 100%"};
}

bool DrawDeckCard(const StudyDeck& d, int index, float cx, float cy,
                  float sx, float sy, float s) {
    const float cw = 287 * sx;
    const float ch = 235 * sy;
    const float bandH = 86 * sy;

    StBox(cx, cy, cw, ch, kWhite, 8 * s, true);
    StBox(cx, cy, cw, bandH, d.warm ? kCream : kMint, 8 * s, false, ImDrawFlags_RoundCornersTop);
    StCenter(d.symbol.c_str(), cx, cy, cw, bandH, 1.8f * s, kTeal);

    StBox(cx + 13 * sx, cy + 102 * sy, 62 * sx, 17 * sy, kMint, 4 * s);
    StCenter(d.tag.c_str(), cx + 13 * sx, cy + 102 * sy, 62 * sx, 17 * sy, 0.55f * s, kTeal);
    std::string meta = std::to_string(d.cards) + " cards - " + std::to_string(d.minutes) + " min";
    StLabel(meta.c_str(), cx + 88 * sx, cy + 103 * sy, 0.55f * s, kGray);

    StLabel(d.title.c_str(), cx + 13 * sx, cy + 128 * sy, 0.95f * s, kInk);
    StLabel(d.desc.c_str(), cx + 13 * sx, cy + 156 * sy, 0.6f * s, kGray);

    StBox(cx + 13 * sx, cy + 182 * sy, 262 * sx, 4 * sy, kTrack, 2 * s);
    if (d.progress > 0.0f) {
        StBox(cx + 13 * sx, cy + 182 * sy, 262 * sx * d.progress, 4 * sy, kTeal, 2 * s);
    }

    std::string label = d.progress > 0.0f
        ? "Continue - " + std::to_string(static_cast<int>(d.progress * 100)) + "%"
        : std::string("Start studying");
    std::string id = label + "##study" + std::to_string(index);
    return StButton(id.c_str(), cx + 13 * sx, cy + 197 * sy, 262 * sx, 33 * sy,
                    kTeal, kWhite, 0.7f * s, 5 * s);
}
}

void StudyModeScreen(GLFWwindow* window) {
    BasicScreen("StudyMode", window);

    ImVec2 win = ImGui::GetWindowSize();
    const float sx = win.x / 1136.0f;
    const float sy = win.y / 789.0f;
    float s = sx < sy ? sx : sy;
    if (s < 0.6f) s = 0.6f;
    if (s > 2.0f) s = 2.0f;

    ImGui::PushStyleColor(ImGuiCol_Text, kInk);
    ImDrawList* dl = ImGui::GetWindowDrawList();

    // ---------- Top bar (sidebar area stays empty) ----------
    StBox(177 * sx, 0, win.x - 177 * sx, 60 * sy, kWhite, 0);
    StBox(202 * sx, 14 * sy, 395 * sx, 30 * sy, kField, 6 * s);
    StLabel("Search decks, cards, concepts...", 228 * sx, 22 * sy, 0.7f * s, kGray);
    StLabel("Saved locally - Synced", 820 * sx, 22 * sy, 0.7f * s, kTeal);
    StButton("+ New deck", 979 * sx, 14 * sy, 126 * sx, 31 * sy, kTeal, kWhite, 0.75f * s, 6 * s);

    // ---------- Title row ----------
    StLabel("Ready for your next discovery?", 208 * sx, 86 * sy, 1.6f * s, kInk);
    StLabel("Welcome back. A little learning goes a long way.", 208 * sx, 128 * sy, 0.75f * s, kGray);
    StButton("Import deck", 971 * sx, 88 * sy, 134 * sx, 33 * sy, kWhite, kInk, 0.75f * s, 6 * s);

    // ---------- Continue learning card ----------
    StudyDeck cur = GetCurrentDeck();
    StBox(208 * sx, 162 * sy, 597 * sx, 193 * sy, kSide, 10 * s);
    StLabel("CONTINUE LEARNING", 228 * sx, 187 * sy, 0.55f * s, kSoft);
    StLabel(cur.title.c_str(), 228 * sx, 212 * sy, 1.6f * s, kWhite);
    std::string sub = "Card " + std::to_string(GetCurrentCard()) + " of " + std::to_string(cur.cards) +
                      " - " + cur.desc;
    StLabel(sub.c_str(), 228 * sx, 258 * sy, 0.72f * s, kSoft);
    StBox(228 * sx, 288 * sy, 553 * sx, 4 * sy, ImVec4(0.93f, 0.93f, 0.90f, 1.0f), 2 * s);
    StBox(228 * sx, 288 * sy, 553 * sx * cur.progress, 4 * sy, kTeal, 2 * s);
    if (StButton("Resume learning >##resume", 228 * sx, 308 * sy, 174 * sx, 33 * sy,
                 kAmber, kInk, 0.75f * s, 5 * s)) {
        // continue this deck (Study engine later)
    }
    std::string done = std::to_string(static_cast<int>(cur.progress * 100)) + "% complete";
    StLabelRight(done.c_str(), 781 * sx, 320 * sy, 0.65f * s, kSoft);

    // ---------- Streak card ----------
    StudyStats st = GetStats();
    StBox(824 * sx, 162 * sy, 281 * sx, 193 * sy, kMint, 10 * s);
    std::string streak = std::to_string(st.streakDays) + " days of curiosity";
    StLabel(streak.c_str(), 843 * sx, 192 * sy, 1.1f * s, kInk);
    StLabel("You are building a brilliant habit.", 843 * sx, 230 * sy, 0.7f * s, kGray);
    for (int i = 0; i < 7; i++) {
        const float bx = (843 + 35 * i) * sx;
        const float by = 263 * sy;
        const float bw = 28 * sx;
        const float bh = 28 * sy;
        const bool on = i < st.daysDoneThisWeek;
        StBox(bx, by, bw, bh, on ? kTeal : kTrack, 5 * s);
        if (on) {
            ImVec2 p1(bx + bw * 0.27f, by + bh * 0.52f);
            ImVec2 p2(bx + bw * 0.43f, by + bh * 0.68f);
            ImVec2 p3(bx + bw * 0.73f, by + bh * 0.32f);
            dl->AddLine(p1, p2, Col(kWhite), 2.0f * s);
            dl->AddLine(p2, p3, Col(kWhite), 2.0f * s);
        }
    }
    StLabel("One lesson today keeps your streak alive.", 843 * sx, 320 * sy, 0.62f * s, kTeal);

    // ---------- Three stat boxes ----------
    const float statX[3] = {208.0f, 513.0f, 818.0f};
    const std::string statValue[3] = {
        std::to_string(st.lessonsCompleted),
        std::to_string(st.averageScore) + "%",
        std::to_string(st.overallProgress) + "%"};
    const char* statLabel[3] = {"Lessons completed", "Average score", "Overall progress"};
    for (int i = 0; i < 3; i++) {
        StBox(statX[i] * sx, 375 * sy, 287 * sx, 77 * sy, kWhite, 8 * s, true);
        StLabel(statValue[i].c_str(), (statX[i] + 16) * sx, 386 * sy, 1.5f * s, kInk);
        StLabel(statLabel[i], (statX[i] + 16) * sx, 430 * sy, 0.65f * s, kGray);
    }

    // ---------- Keep exploring ----------
    StLabel("Keep exploring", 208 * sx, 484 * sy, 1.0f * s, kInk);
    if (StButton("Browse all lessons >##browse", 940 * sx, 480 * sy, 165 * sx, 24 * sy,
                 kClear, kTeal, 0.65f * s, 4 * s)) {
        // go to the Explore decks screen (navigation later)
    }

    std::vector<StudyDeck> decks = GetKeepExploring();
    for (int i = 0; i < static_cast<int>(decks.size()) && i < 3; i++) {
        if (DrawDeckCard(decks[i], i, statX[i] * sx, 513 * sy, sx, sy, s)) {
            // open this deck (backend later)
        }
    }

    // ---------- Recently completed ----------
    std::string recent = "Recently completed:  ";
    std::vector<std::string> list = GetRecentlyCompleted();
    for (size_t i = 0; i < list.size(); i++) {
        if (i > 0) recent += "   |   ";
        recent += list[i];
    }
    StLabel(recent.c_str(), 208 * sx, 767 * sy, 0.6f * s, kGray);

    ImGui::PopStyleColor();
    EndBasicScreen();
}