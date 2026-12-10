/* Text.cpp */

#include "Text.h"
#include "../fonts/Font.h"
#include "../constants/Constants.h"
#include "../constants/Colors.h"
#include <algorithm>
#include <string>
#include <imgui.h>

using std::string;

float TextScale() {
    ImVec2 vp = ImGui::GetMainViewport()->Size;
    float sx = vp.x / Constants::BaseWindowWidth;
    float sy = vp.y / Constants::BaseWindowHeight;
    return std::clamp(std::min(sx, sy), 0.6f, 2.0f);
}

ImVec2 HeadingSize(const string& text, float scale) {
    ImGui::SetWindowFontScale(scale * TextScale());
    ImGui::PushFont(Font::Bold);

    ImVec2 size = ImGui::CalcTextSize(text.c_str());

    ImGui::PopFont();
    ImGui::SetWindowFontScale(1.0f);
    return size;
}

ImVec2 TagLineSize(const string& text, float scale) {
    // Tags and headings both use the bold font at scale * TextScale()
    return HeadingSize(text, scale);
}

float ParagraphLineHeight() {
    ImGui::SetWindowFontScale(TextScale());
    ImGui::PushFont(Font::Regular);

    float h = ImGui::CalcTextSize("Ag").y;

    ImGui::PopFont();
    ImGui::SetWindowFontScale(1.0f);
    return h;
}

float ParagraphHeight(const string& text, float wrapWidth) {
    ImGui::SetWindowFontScale(TextScale());
    ImGui::PushFont(Font::Regular);

    float h = ImGui::CalcTextSize(text.c_str(), nullptr, false, wrapWidth).y;

    ImGui::PopFont();
    ImGui::SetWindowFontScale(1.0f);
    return h;
}


void Heading(string text, ImVec2 pos, float padding, float scale, ImVec4 color)
{
    const char* Title = text.c_str();

    ImGui::PushStyleColor(ImGuiCol_Text, color);

    ImGui::SetWindowFontScale(scale * TextScale());
    ImGui::PushFont(Font::Bold);

    ImVec2 titleSize = ImGui::CalcTextSize(Title);

    pos.x += padding;
    pos.y -= titleSize.y / 2.0f;

    ImGui::SetCursorPos(pos);
    ImGui::TextUnformatted(Title);

    ImGui::PopFont();
    ImGui::SetWindowFontScale(1.0f);
    ImGui::PopStyleColor();
}

float Paragraph(string text, ImVec2 pos, float padX, float padY, Alignment alignment, ImVec4 color, float scale, ImFont* font) {
    const char* textToRender = text.c_str();

    ImGui::PushStyleColor(ImGuiCol_Text, color);

    ImGui::SetWindowFontScale(scale * TextScale());
    ImGui::PushFont(font ? font : Font::Regular);

    ImVec2 paragraphTextSize = ImGui::CalcTextSize(textToRender);

    if (alignment == Alignment::RIGHT) {
        pos.x -= paragraphTextSize.x + padX;
    }
    else if (alignment == Alignment::LEFT) {
        pos.x += padX;
    }
    else if (alignment == Alignment::CENTER) {
        pos.x -= paragraphTextSize.x / 2.0f;
    }

    pos.y += padY;
    pos.y -= paragraphTextSize.y / 2.0f;

    ImGui::SetCursorPos(pos);

    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextUnformatted(textToRender);
    ImGui::PopTextWrapPos();

    // Height of what was actually drawn (counts wrapped lines)
    float renderedHeight = ImGui::GetItemRectSize().y;

    ImGui::PopFont();
    ImGui::SetWindowFontScale(1.0f);
    ImGui::PopStyleColor();

    return renderedHeight;
}

void TagLine(string text, ImVec2 pos, float scale, float padX, float padY, ImVec4 color) {
    const char* charText = text.c_str();

    ImGui::PushStyleColor(ImGuiCol_Text, color);

    ImGui::SetWindowFontScale(scale * TextScale());
    ImGui::PushFont(Font::Bold);

    ImVec2 titleSize = ImGui::CalcTextSize(charText);

    pos.x += padX;
    pos.y += padY;

    pos.y -= titleSize.y / 2.0f;

    ImGui::SetCursorPos(pos);

    ImGui::TextUnformatted(charText);

    ImGui::PopFont();
    ImGui::SetWindowFontScale(1.0f);
    ImGui::PopStyleColor();
}

ImVec2 TextSize(const string& text, float scale, ImFont* font) {
    ImGui::SetWindowFontScale(scale * TextScale());
    ImGui::PushFont(font ? font : Font::Regular);

    ImVec2 size = ImGui::CalcTextSize(text.c_str());

    ImGui::PopFont();
    ImGui::SetWindowFontScale(1.0f);
    return size;
}

string FitText(const string& text, float maxWidth, float scale, ImFont* font) {
    if (TextSize(text, scale, font).x <= maxWidth)
        return text;

    string s = text;
    while (!s.empty()) {
        // remove the last character (a UTF-8 character can be several bytes long)
        size_t i = s.size() - 1;
        while (i > 0 && (static_cast<unsigned char>(s[i]) & 0xC0) == 0x80)
            i--;
        s.erase(i);

        string candidate = s + "...";
        if (TextSize(candidate, scale, font).x <= maxWidth)
            return candidate;
    }
    return "";
}
