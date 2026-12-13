/* DesignerWidgets.cpp */

#include "DesignerWidgets.h"
#include "../../shared/fonts/Font.h"
#include "../../shared/constants/Colors.h"
#include "../../shared/text/Text.h"

#include <algorithm>
#include <cfloat>
#include <imgui.h>

namespace {

    ImVec2 Add(ImVec2 a, ImVec2 b) { return ImVec2(a.x + b.x, a.y + b.y); }

    ImVec4 Shade(const ImVec4& c, float f) { return ImVec4(c.x * f, c.y * f, c.z * f, c.w); }

    ImU32 U32(const ImVec4& c) { return ImGui::ColorConvertFloat4ToU32(c); }

    float Stroke() { return std::max(1.2f, UI::S(1.5f)); }

    // Lets ImGui::InputText edit a std::string directly (same idea as imgui_stdlib).
    int ResizeCallback(ImGuiInputTextCallbackData* data) {
        if (data->EventFlag == ImGuiInputTextFlags_CallbackResize) {
            std::string* str = static_cast<std::string*>(data->UserData);
            str->resize(data->BufTextLen);
            data->Buf = str->data();
        }
        return 0;
    }

    constexpr int FieldColorCount = 8;
    constexpr int FieldVarCount = 3;

    void PushFieldStyle(const ImVec4& bg, bool border, ImVec2 padding) {
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, UI::S(7.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, border ? 1.0f : 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, padding);

        ImGui::PushStyleColor(ImGuiCol_FrameBg, bg);
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, bg);
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, bg);
        ImGui::PushStyleColor(ImGuiCol_Border, Colors::FieldBorder);
        ImGui::PushStyleColor(ImGuiCol_Text, Colors::PrimaryDarkColor);
        ImGui::PushStyleColor(ImGuiCol_TextDisabled, UI::WithAlpha(Colors::Gray, 0.7f));
        ImGui::PushStyleColor(ImGuiCol_TextSelectedBg, UI::WithAlpha(Colors::PrimaryLightColor, 0.25f));
        ImGui::PushStyleColor(ImGuiCol_InputTextCursor, Colors::PrimaryDarkColor);

        UI::PushFontPx(Font::Regular, 13.0f);
    }

    void PopFieldStyle() {
        UI::PopFontPx();
        ImGui::PopStyleColor(FieldColorCount);
        ImGui::PopStyleVar(FieldVarCount);
    }

    // Green outline on the field that currently has keyboard focus.
    void FocusOutline() {
        if (!ImGui::IsItemActive())
            return;

        ImGui::GetWindowDrawList()->AddRect(
            ImGui::GetItemRectMin(),
            ImGui::GetItemRectMax(),
            U32(Colors::PrimaryLightColor),
            UI::S(7.0f),
            0,
            1.5f
        );
    }
}

namespace UI {

    float S(float px) { return px * TextScale(); }

    ImVec4 WithAlpha(const ImVec4& c, float a) { return ImVec4(c.x, c.y, c.z, a); }

    void PushFontPx(ImFont* font, float px) { ImGui::PushFont(font, S(px)); }
    void PopFontPx() { ImGui::PopFont(); }

    ImVec2 MeasureText(const std::string& text, ImFont* font, float px) {
        PushFontPx(font, px);
        ImVec2 size = ImGui::CalcTextSize(text.c_str());
        PopFontPx();
        return size;
    }

    void HandCursorIfHovered() {
        if (ImGui::IsItemHovered())
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }

    std::string FitLabel(const std::string& text, ImFont* font, float px, float width) {
        if (MeasureText(text, font, px).x <= width)
            return text;
        std::string cut = text;
        while (!cut.empty() && MeasureText(cut + "...", font, px).x > width) {
            // Remove one whole character, which can be several bytes.
            while (cut.size() > 1 && ((unsigned char)cut.back() & 0xC0) == 0x80)
                cut.pop_back();
            cut.pop_back();
        }
        return cut + "...";
    }

    void Text(const std::string& text, float px, ImFont* font, const ImVec4& color, bool wrap) {
        PushFontPx(font, px);
        ImGui::PushStyleColor(ImGuiCol_Text, color);
        if (wrap) ImGui::PushTextWrapPos(0.0f);
        ImGui::TextUnformatted(text.c_str());
        if (wrap) ImGui::PopTextWrapPos();
        ImGui::PopStyleColor();
        PopFontPx();
    }

    void DrawLabel(ImVec2 pos, const std::string& text, float px, ImFont* font, const ImVec4& color) {
        PushFontPx(font, px);
        ImGui::GetWindowDrawList()->AddText(ImGui::GetFont(), ImGui::GetFontSize(), pos, U32(color), text.c_str());
        PopFontPx();
    }

    void Gap(float px) { ImGui::Dummy(ImVec2(0.0f, S(px))); }

    void Divider() {
        Gap(6.0f);
        ImVec2 p = ImGui::GetCursorScreenPos();
        float w = ImGui::GetContentRegionAvail().x;
        ImGui::GetWindowDrawList()->AddLine(p, ImVec2(p.x + w, p.y), U32(Colors::BorderColor), 1.0f);
        Gap(10.0f);
    }

    void PageTitle(const std::string& title, const std::string& breadcrumb) {
        Text(title, 17.0f, Font::Bold, Colors::PrimaryDarkColor);
        Text(breadcrumb, 11.0f, Font::Regular, Colors::Gray);
    }

    void SectionLabel(const char* text) { Text(text, 10.5f, Font::Bold, Colors::Gray); }

    void FieldLabel(const char* text) { Text(text, 12.0f, Font::Bold, Colors::PrimaryDarkColor); }

    void Hint(const char* text) { Text(text, 11.5f, Font::Regular, Colors::Gray, true); }

    bool TextField(const char* id, std::string& value, float width, const char* hint, float multilineHeight) {
        PushFieldStyle(Colors::White, true, ImVec2(S(12.0f), S(10.0f)));

        bool changed;
        if (multilineHeight > 0.0f) {
            changed = ImGui::InputTextMultiline(
                id, value.data(), value.capacity() + 1,
                ImVec2(width, S(multilineHeight)),
                ImGuiInputTextFlags_CallbackResize, ResizeCallback, &value);
        }
        else {
            ImGui::SetNextItemWidth(width);
            changed = ImGui::InputTextWithHint(
                id, hint, value.data(), value.capacity() + 1,
                ImGuiInputTextFlags_CallbackResize, ResizeCallback, &value);
        }

        FocusOutline();
        PopFieldStyle();
        return changed;
    }

    bool CodeField(const char* id, std::string& value, float width, float height) {
        PushFieldStyle(Colors::White, true, ImVec2(S(12.0f), S(10.0f)));
        PushFontPx(Font::Code, 13.0f);
        const bool changed = ImGui::InputTextMultiline(
            id, value.data(), value.capacity() + 1, ImVec2(width, S(height)),
            ImGuiInputTextFlags_CallbackResize | ImGuiInputTextFlags_AllowTabInput, ResizeCallback, &value);
        PopFontPx();
        FocusOutline();
        PopFieldStyle();
        return changed;
    }

    bool InlineTextField(const char* id, std::string& value, float width, const char* hint) {
        PushFieldStyle(ImVec4(0, 0, 0, 0), false, ImVec2(S(4.0f), S(6.0f)));
        ImGui::SetNextItemWidth(width);
        bool changed = ImGui::InputTextWithHint(
            id, hint, value.data(), value.capacity() + 1,
            ImGuiInputTextFlags_CallbackResize, ResizeCallback, &value);
        PopFieldStyle();
        return changed;
    }

    bool Dropdown(const char* id, int& index, const char* const items[], int count, float width) {
        index = std::clamp(index, 0, count - 1);

        PushFieldStyle(Colors::White, true, ImVec2(S(12.0f), S(10.0f)));
        ImGui::PushStyleColor(ImGuiCol_PopupBg, Colors::White);
        ImGui::PushStyleColor(ImGuiCol_Header, Colors::PrimaryLightBackground);
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, Colors::PrimaryLightBackground);
        ImGui::PushStyleColor(ImGuiCol_HeaderActive, Colors::PrimaryLightBackground);
        ImGui::PushStyleColor(ImGuiCol_Button, Colors::White);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Colors::White);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, Colors::White);
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, S(8.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 1.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(S(6.0f), S(6.0f)));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(S(6.0f), S(6.0f)));

        bool changed = false;
        ImGui::SetNextItemWidth(width);

        if (ImGui::BeginCombo(id, items[index])) {
            for (int i = 0; i < count; i++) {
                const bool isSelected = (i == index);
                if (ImGui::Selectable(items[i], isSelected)) {
                    changed = (i != index);
                    index = i;
                }
                if (isSelected)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        HandCursorIfHovered();

        ImGui::PopStyleVar(4);
        ImGui::PopStyleColor(7);
        PopFieldStyle();
        return changed;
    }

    bool CheckToggle(const char* label, bool& value) {
        const float px = 12.0f;
        ImVec2 textSize = MeasureText(label, Font::Medium, px);
        const float icon = textSize.y;
        const float gap = S(6.0f);

        ImVec2 p = ImGui::GetCursorScreenPos();

        ImGui::PushID(label);
        bool clicked = ImGui::InvisibleButton("##toggle", ImVec2(icon + gap + textSize.x, textSize.y));
        ImGui::PopID();
        HandCursorIfHovered();

        if (clicked)
            value = !value;

        const ImVec4 color = value ? Colors::PrimaryLightColor : Colors::Gray;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 center(p.x + icon * 0.5f, p.y + icon * 0.5f);

        if (value) {
            DrawCheck(dl, center, icon * 0.6f, U32(color));
        }
        else {
            const float half = icon * 0.28f;
            dl->AddRect(ImVec2(center.x - half, center.y - half), ImVec2(center.x + half, center.y + half), U32(color), S(2.0f), 0, 1.2f);
        }

        DrawLabel(ImVec2(p.x + icon + gap, p.y), label, px, Font::Medium, color);
        return clicked;
    }

    bool LinkButton(const char* id, const char* label, const ImVec4& color, float px, bool trailingCross) {
        ImVec2 textSize = MeasureText(label, Font::Medium, px);
        const float crossSize = trailingCross ? textSize.y * 0.45f : 0.0f;
        const float crossGap = trailingCross ? S(5.0f) : 0.0f;

        ImVec2 p = ImGui::GetCursorScreenPos();
        bool clicked = ImGui::InvisibleButton(id, ImVec2(textSize.x + crossGap + crossSize, textSize.y));
        HandCursorIfHovered();

        ImVec4 c = ImGui::IsItemHovered() ? Shade(color, 0.75f) : color;
        DrawLabel(p, label, px, Font::Medium, c);

        if (trailingCross) {
            DrawCross(ImGui::GetWindowDrawList(),
                ImVec2(p.x + textSize.x + crossGap + crossSize * 0.5f, p.y + textSize.y * 0.55f),
                crossSize, U32(c));
        }
        return clicked;
    }

    bool FlatButton(const char* label, ImVec2 size, ButtonKind kind, bool trailingArrow, bool enabled, float px) {
        ImVec4 bg, fg;
        ImVec4 border(0, 0, 0, 0);

        switch (kind) {
        case ButtonKind::Primary: bg = Colors::PrimaryLightColor;      fg = Colors::White; break;
        case ButtonKind::Soft:    bg = Colors::PrimaryLightBackground; fg = Colors::PrimaryLightColor; break;
        case ButtonKind::Neutral: bg = Colors::Neutral;                fg = Colors::PrimaryDarkColor; break;
        case ButtonKind::Accent:  bg = Colors::Secondary;              fg = Colors::PrimaryDarkColor; break;
        case ButtonKind::Outline:
        default:                  bg = Colors::White;                  fg = Colors::PrimaryDarkColor; border = Colors::FieldBorder; break;
        }

        const ImVec2 textSize = MeasureText(label, Font::Bold, px);
        const float arrowSize = trailingArrow ? textSize.y * 0.6f : 0.0f;
        const float arrowGap = trailingArrow ? S(6.0f) : 0.0f;
        const float contentW = textSize.x + arrowGap + arrowSize;

        if (size.x <= 0.0f) size.x = contentW + S(32.0f);
        if (size.y <= 0.0f) size.y = S(34.0f);

        const ImVec2 p = ImGui::GetCursorScreenPos();
        bool clicked = ImGui::InvisibleButton(label, size) && enabled;

        const bool hovered = enabled && ImGui::IsItemHovered();
        const bool held = enabled && ImGui::IsItemActive();
        if (hovered)
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

        ImVec4 fill = bg;
        if (held)         fill = Shade(bg, kind == ButtonKind::Primary ? 0.82f : 0.92f);
        else if (hovered) fill = Shade(bg, kind == ButtonKind::Primary ? 0.90f : 0.96f);

        if (!enabled) {
            fill.w *= 0.55f;
            fg.w *= 0.45f;
        }

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 max = Add(p, size);
        dl->AddRectFilled(p, max, U32(fill), S(7.0f));
        if (border.w > 0.0f)
            dl->AddRect(p, max, U32(border), S(7.0f), 0, 1.0f);

        const ImVec2 textPos(p.x + (size.x - contentW) * 0.5f, p.y + (size.y - textSize.y) * 0.5f);
        DrawLabel(textPos, label, px, Font::Bold, fg);

        if (trailingArrow) {
            DrawArrowRight(dl,
                ImVec2(textPos.x + textSize.x + arrowGap + arrowSize * 0.5f, p.y + size.y * 0.5f),
                arrowSize, U32(fg));
        }

        return clicked;
    }

    void BeginPanel(const char* id, float paddingX, float paddingY) {
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Colors::White);
        ImGui::PushStyleColor(ImGuiCol_Border, Colors::BorderColor);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, S(12.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 1.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(S(paddingX), S(paddingY)));

        ImGui::BeginChild(
            id,
            ImVec2(0.0f, 0.0f),
            ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse
        );

        ImGui::PopStyleVar(3);
        ImGui::PopStyleColor(2);
    }

    void EndPanel() { ImGui::EndChild(); }

    // ---- Icons --------------------------------------------------------------

    void DrawCheck(ImDrawList* dl, ImVec2 c, float s, ImU32 color) {
        ImVec2 pts[3] = {
            ImVec2(c.x - s * 0.45f, c.y + s * 0.02f),
            ImVec2(c.x - s * 0.12f, c.y + s * 0.32f),
            ImVec2(c.x + s * 0.45f, c.y - s * 0.35f)
        };
        dl->AddPolyline(pts, 3, color, ImDrawFlags_None, Stroke());
    }

    void DrawGrip(ImDrawList* dl, ImVec2 c, float s, ImU32 color) {
        const float r = std::max(1.0f, s * 0.09f);
        for (int col = 0; col < 2; col++) {
            for (int row = 0; row < 3; row++) {
                dl->AddCircleFilled(
                    ImVec2(c.x + (col - 0.5f) * s * 0.32f, c.y + (row - 1) * s * 0.32f),
                    r, color);
            }
        }
    }

    void DrawArrowRight(ImDrawList* dl, ImVec2 c, float s, ImU32 color) {
        const float h = s * 0.5f;
        const ImVec2 tip(c.x + h, c.y);
        dl->AddLine(ImVec2(c.x - h, c.y), tip, color, Stroke());
        dl->AddLine(ImVec2(tip.x - s * 0.38f, c.y - s * 0.36f), tip, color, Stroke());
        dl->AddLine(ImVec2(tip.x - s * 0.38f, c.y + s * 0.36f), tip, color, Stroke());
    }

    void DrawChevronLeft(ImDrawList* dl, ImVec2 c, float s, ImU32 color) {
        ImVec2 pts[3] = {
            ImVec2(c.x + s * 0.22f, c.y - s * 0.45f),
            ImVec2(c.x - s * 0.22f, c.y),
            ImVec2(c.x + s * 0.22f, c.y + s * 0.45f)
        };
        dl->AddPolyline(pts, 3, color, ImDrawFlags_None, Stroke());
    }

    void DrawCross(ImDrawList* dl, ImVec2 c, float s, ImU32 color) {
        const float h = s * 0.5f;
        dl->AddLine(ImVec2(c.x - h, c.y - h), ImVec2(c.x + h, c.y + h), color, 1.2f);
        dl->AddLine(ImVec2(c.x - h, c.y + h), ImVec2(c.x + h, c.y - h), color, 1.2f);
    }

    void DrawUndo(ImDrawList* dl, ImVec2 c, float s, ImU32 color, bool redo) {
        const float r = s * 0.38f;
        const ImVec2 arcCenter(c.x, c.y + r * 0.35f);

        const float pi = 3.14159265f;
        dl->PathArcTo(arcCenter, r, pi, 2.0f * pi, 14);
        dl->PathStroke(color, ImDrawFlags_None, Stroke());

        // Arrow head on the left end for undo, on the right end for redo
        const float endX = redo ? arcCenter.x + r : arcCenter.x - r;
        dl->AddTriangleFilled(
            ImVec2(endX - r * 0.45f, arcCenter.y - r * 0.05f),
            ImVec2(endX + r * 0.45f, arcCenter.y - r * 0.05f),
            ImVec2(endX, arcCenter.y + r * 0.5f),
            color);
    }

    void DrawPlay(ImDrawList* dl, ImVec2 c, float s, ImU32 color) {
        const float h = s * 0.5f;
        ImVec2 pts[4] = {
            ImVec2(c.x - h * 0.7f, c.y - h),
            ImVec2(c.x + h, c.y),
            ImVec2(c.x - h * 0.7f, c.y + h),
            ImVec2(c.x - h * 0.7f, c.y - h)
        };
        dl->AddPolyline(pts, 4, color, ImDrawFlags_None, Stroke());
    }
}
