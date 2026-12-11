/* Text.h */
#pragma once

#include <string>
#include <imgui.h>
#include "../constants/Constants.h"
#include "../constants/Colors.h"

enum class Alignment {
	LEFT,
	RIGHT,
	CENTER    // pos.x is the middle of the text
};

float TextScale();

ImVec2 HeadingSize(const std::string& text, float scale);
ImVec2 TagLineSize(const std::string& text, float scale);
float  ParagraphLineHeight();
float  ParagraphHeight(const std::string& text, float wrapWidth);


void Heading(std::string text, ImVec2 pos, float padding, float scale, ImVec4 color = Colors::PrimaryDarkColor);

// `scale` and `font` are optional: scale 1.0 + Regular font is what Paragraph always used before.
float Paragraph(std::string text, ImVec2 pos, float padX, float padY, Alignment alignment, ImVec4 color = Colors::Gray, float scale = 1.0f, ImFont* font = nullptr);

void TagLine(std::string text, ImVec2 pos, float scale, float padX, float padY, ImVec4 color = Colors::PrimaryLightColor);

// Size (width, height) that `text` takes on one line. font == nullptr means Font::Regular.
ImVec2 TextSize(const std::string& text, float scale = 1.0f, ImFont* font = nullptr);

// Returns `text` unchanged if it fits in maxWidth, otherwise cuts it and adds "..."
std::string FitText(const std::string& text, float maxWidth, float scale = 1.0f, ImFont* font = nullptr);
