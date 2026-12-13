/* DesignerWidgets.h
 *
 * Small form widgets used by the lesson designer screens. Every size is given in
 * "design pixels" for the base 1100x800 window and scaled with TextScale().
 * All widgets flow at the current ImGui cursor.
 */
#pragma once

#include <imgui.h>
#include <string>

struct ImFont;

namespace UI {

    enum class ButtonKind {
        Primary,   // filled green, white text
        Soft,      // light green, green text
        Neutral,   // warm grey, dark text
        Outline,   // white with border, dark text
        Accent     // amber, dark text
    };

    float S(float px);
    ImVec4 WithAlpha(const ImVec4& c, float a);

    void PushFontPx(ImFont* font, float px);
    void PopFontPx();
    ImVec2 MeasureText(const std::string& text, ImFont* font, float px);

    // The text, cut short with "..." when it is wider than `width` pixels.
    std::string FitLabel(const std::string& text, ImFont* font, float px, float width);

    // Plain text at the cursor.
    void Text(const std::string& text, float px, ImFont* font, const ImVec4& color, bool wrap = false);
    // Draws text without moving the cursor. `pos` is in screen space.
    void DrawLabel(ImVec2 pos, const std::string& text, float px, ImFont* font, const ImVec4& color);

    void Gap(float px);
    void Divider();

    void PageTitle(const std::string& title, const std::string& breadcrumb);
    void SectionLabel(const char* text);   // "ANSWER OPTIONS"
    void FieldLabel(const char* text);     // "Question"
    void Hint(const char* text);           // small grey helper text

    bool TextField(const char* id, std::string& value, float width, const char* hint = "", float multilineHeight = 0.0f);
    // Several lines in the code font. Tab types a tab.
    bool CodeField(const char* id, std::string& value, float width, float height);
    // Borderless text input, used inside answer / ordering rows.
    bool InlineTextField(const char* id, std::string& value, float width, const char* hint);
    bool Dropdown(const char* id, int& index, const char* const items[], int count, float width);
    bool CheckToggle(const char* label, bool& value);
    bool LinkButton(const char* id, const char* label, const ImVec4& color, float px = 12.0f, bool trailingCross = false);

    bool FlatButton(const char* label, ImVec2 size, ButtonKind kind, bool trailingArrow = false, bool enabled = true, float px = 13.0f);

    // Begins a white rounded panel whose height follows its content.
    void BeginPanel(const char* id, float paddingX = 22.0f, float paddingY = 20.0f);
    void EndPanel();

    // Icons drawn with the draw list (the font may not contain these glyphs).
    void DrawCheck(ImDrawList* dl, ImVec2 center, float size, ImU32 color);
    void DrawGrip(ImDrawList* dl, ImVec2 center, float size, ImU32 color);
    void DrawArrowRight(ImDrawList* dl, ImVec2 center, float size, ImU32 color);
    void DrawChevronLeft(ImDrawList* dl, ImVec2 center, float size, ImU32 color);
    void DrawCross(ImDrawList* dl, ImVec2 center, float size, ImU32 color);
    void DrawUndo(ImDrawList* dl, ImVec2 center, float size, ImU32 color, bool redo);
    void DrawPlay(ImDrawList* dl, ImVec2 center, float size, ImU32 color);

    void HandCursorIfHovered();
}
