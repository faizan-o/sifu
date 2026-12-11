/* EmptyState.cpp */
#include "EmptyState.h"
#include "../buttons/Button.h"
#include "../image/Image.h"
#include "../text/Text.h"
#include "../fonts/Font.h"
#include "../constants/Colors.h"

namespace {
    // All values are in "design pixels": they get multiplied by TextScale() when used.
    // Vertical positions are measured from the top of the card.
    constexpr float CardRounding = 12.0f;

    constexpr float ImageTop = 22.0f;
    constexpr float ImageWidth = 228.0f;
    constexpr float ImageHeight = 161.0f;

    constexpr float TitleCenterY = 223.0f;
    constexpr float SubtitleCenterY = 256.0f;
    constexpr float ButtonCenterY = 314.0f;
    constexpr float FootnoteCenterY = 380.0f;

    constexpr float ButtonHeight = 31.0f;
    constexpr float PrimaryButtonWidth = 191.0f;
    constexpr float SecondaryButtonWidth = 170.0f;
    constexpr float ButtonGap = 18.0f;

    constexpr float TitleScale = 1.60f;
    constexpr float SubtitleScale = 0.78f;
    constexpr float FootnoteScale = 0.67f;
    constexpr float ButtonTextScale = 0.68f;
}

EmptyStateAction EmptyState(const EmptyStateData& data, ImVec2 pos, ImVec2 size)
{
    const float k = TextScale();
    EmptyStateAction action = EmptyStateAction::None;

    ImGui::SetCursorPos(pos);

    ImGui::PushStyleColor(ImGuiCol_ChildBg, Colors::White);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, CardRounding * k);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));

    ImGui::BeginChild("##emptyState", size, ImGuiChildFlags_None,
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor();

    const float centerX = size.x * 0.5f;
    const float maxTextWidth = size.x - 40.0f * k;

    // ---- Picture (centered) ------------------------------------------------
    const float imageW = ImageWidth * k;
    ImGui::SetCursorPos(ImVec2(centerX - imageW * 0.5f, ImageTop * k));
    Image::DrawImage(data.imagePath, ImVec2(imageW, ImageHeight * k));

    // ---- Title (centered) --------------------------------------------------
    const std::string title = FitText(data.title, maxTextWidth, TitleScale, Font::Bold);
    const float titleW = HeadingSize(title, TitleScale).x;
    Heading(title, ImVec2(centerX - titleW * 0.5f, TitleCenterY * k), 0.0f, TitleScale, Colors::PrimaryDarkColor);

    // ---- Subtitle + footnote (centered) ---------------------------------------
    Paragraph(FitText(data.subtitle, maxTextWidth, SubtitleScale),
              ImVec2(centerX, SubtitleCenterY * k), 0.0f, 0.0f, Alignment::CENTER, Colors::Gray, SubtitleScale);

    Paragraph(FitText(data.footnote, maxTextWidth, FootnoteScale),
              ImVec2(centerX, FootnoteCenterY * k), 0.0f, 0.0f, Alignment::CENTER,
              Colors::WithAlpha(Colors::Gray, 0.8f), FootnoteScale);

    // ---- The two buttons, side by side, centered as a pair ----------------------
    const float primaryW = PrimaryButtonWidth * k;
    const float secondaryW = SecondaryButtonWidth * k;
    const float gap = ButtonGap * k;
    const float buttonH = ButtonHeight * k;
    const float rowStartX = centerX - (primaryW + gap + secondaryW) * 0.5f;
    const float rowY = ButtonCenterY * k - buttonH * 0.5f;

    ImGui::SetCursorPos(ImVec2(rowStartX, rowY));
    if (Button(data.primaryLabel.c_str(), ButtonStyle::Primary, ImVec2(primaryW, buttonH), ButtonTextScale))
        action = EmptyStateAction::Primary;

    ImGui::SetCursorPos(ImVec2(rowStartX + primaryW + gap, rowY));
    if (Button(data.secondaryLabel.c_str(), ButtonStyle::Soft, ImVec2(secondaryW, buttonH), ButtonTextScale))
        action = EmptyStateAction::Secondary;

    // ---- Thin outline around the card ----------------------------------------------
    const ImVec2 wp = ImGui::GetWindowPos();
    ImGui::GetWindowDrawList()->AddRect(
        ImVec2(wp.x + 0.5f, wp.y + 0.5f),
        ImVec2(wp.x + size.x - 0.5f, wp.y + size.y - 0.5f),
        ImGui::ColorConvertFloat4ToU32(Colors::BorderColor),
        CardRounding * k, 0, 1.0f);

    ImGui::EndChild();

    return action;
}
