#include "DeckLibraryScreen.h"
#include "../BasicScreen.h"
#include "../../components/shared/image/Image.h"
#include <imgui.h>

namespace {
    const ImVec4 kTeal = ImVec4(0.231f, 0.502f, 0.439f, 1.0f);
    const ImVec4 kInk = ImVec4(0.12f, 0.23f, 0.20f, 1.0f);
    const ImVec4 kGray = ImVec4(0.42f, 0.48f, 0.46f, 1.0f);
    const ImVec4 kWhite = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    const ImVec4 kMint = ImVec4(0.89f, 0.94f, 0.92f, 1.0f);
    const ImVec4 kField = ImVec4(0.95f, 0.95f, 0.93f, 1.0f);

    void DlBox(float x, float y, float w, float h, ImVec4 c, float r, bool border = false) {
        ImDrawList* d = ImGui::GetWindowDrawList();
        d->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), ImGui::ColorConvertFloat4ToU32(c), r);
        if (border) {
            d->AddRect(ImVec2(x, y), ImVec2(x + w, y + h),
                ImGui::ColorConvertFloat4ToU32(ImVec4(0.88f, 0.90f, 0.87f, 1.0f)), r);
        }
    }

    void DlLabel(const char* t, float x, float y, float scale, ImVec4 col) {
        ImGui::SetCursorPos(ImVec2(x, y));
        ImGui::PushStyleColor(ImGuiCol_Text, col);
        ImGui::SetWindowFontScale(scale);
        ImGui::TextUnformatted(t);
        ImGui::SetWindowFontScale(1.0f);
        ImGui::PopStyleColor();
    }

    void DlCenter(const char* t, float cx, float y, float scale, ImVec4 col) {
        ImGui::SetWindowFontScale(scale);
        float w = ImGui::CalcTextSize(t).x;
        ImGui::SetWindowFontScale(1.0f);
        DlLabel(t, cx - w * 0.5f, y, scale, col);
    }

    bool DlButton(const char* label, float x, float y, float w, float h,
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
}

void DeckLibraryScreen(GLFWwindow* window) {
    BasicScreen("DeckLibrary", window);

    ImVec2 win = ImGui::GetWindowSize();
    const float sx = win.x / 1114.0f;
    const float sy = win.y / 773.0f;
    float s = sx < sy ? sx : sy;
    if (s < 0.6f) s = 0.6f;
    if (s > 2.0f) s = 2.0f;

    ImGui::PushStyleColor(ImGuiCol_Text, kInk);

    // ---------- Top bar ----------
    DlBox(173 * sx, 0, win.x - 173 * sx, 59 * sy, kWhite, 0);
    DlBox(198 * sx, 15 * sy, 387 * sx, 30 * sy, kField, 6 * s);
    DlLabel("Search decks, cards, concepts...", 212 * sx, 22 * sy, 0.75f * s, kGray);
    DlLabel("Saved locally - Synced", 803 * sx, 23 * sy, 0.75f * s, kTeal);
    DlButton("+ New deck", 959 * sx, 15 * sy, 124 * sx, 30 * sy, kTeal, kWhite, 0.8f * s, 6 * s);

    // ---------- Title row ----------
    DlLabel("My decks", 204 * sx, 80 * sy, 1.9f * s, kInk);
    DlLabel("Your ideas, organized. Create, edit, and share your lessons.",
        204 * sx, 122 * sy, 0.8f * s, kGray);
    DlButton("Import deck", 813 * sx, 87 * sy, 121 * sx, 31 * sy, kWhite, kInk, 0.8f * s, 6 * s);
    DlButton("+ Create deck", 947 * sx, 87 * sy, 136 * sx, 31 * sy, kTeal, kWhite, 0.8f * s, 6 * s);

    // ---------- Filter row ----------
    DlBox(204 * sx, 157 * sy, 317 * sx, 33 * sy, kWhite, 6 * s);
    DlLabel("Search your decks...", 220 * sx, 166 * sy, 0.75f * s, kGray);
    DlButton("All subjects", 535 * sx, 157 * sy, 132 * sx, 33 * sy, kWhite, kInk, 0.75f * s, 6 * s);
    DlButton("Last modified", 680 * sx, 157 * sy, 148 * sx, 33 * sy, kWhite, kInk, 0.75f * s, 6 * s);
    DlButton("Grid", 940 * sx, 157 * sy, 67 * sx, 33 * sy, kMint, kTeal, 0.75f * s, 6 * s);
    DlButton("List", 1016 * sx, 157 * sy, 67 * sx, 33 * sy, kWhite, kInk, 0.75f * s, 6 * s);

    // ---------- Empty state card ----------
    DlBox(204 * sx, 219 * sy, 879 * sx, 455 * sy, kWhite, 12 * s, true);
    ImGui::SetCursorPos(ImVec2(528 * sx, 241 * sy));
    Image::DrawImage("assets/images/primary.png", ImVec2(231 * sx, 163 * sy), ImVec2(0.0f, 0.0f));

    const float cx = 643.0f * sx;
    DlCenter("Your next big idea starts here.", cx, 430 * sy, 1.5f * s, kInk);
    DlCenter("Create your first deck, or import a lesson someone shared with you.",
        cx, 470 * sy, 0.8f * s, kGray);
    DlButton("+ Create your first deck", 447 * sx, 521 * sy, 196 * sx, 32 * sy, kTeal, kWhite, 0.8f * s, 6 * s);
    DlButton("Import a deck", 658 * sx, 521 * sy, 173 * sx, 32 * sy, kMint, kTeal, 0.8f * s, 6 * s);
    DlCenter("A place for every lesson you haven't imagined yet.", cx, 598 * sy, 0.7f * s, kGray);

    ImGui::PopStyleColor();
    EndBasicScreen();
}