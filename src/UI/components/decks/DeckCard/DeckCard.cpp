/* DeckCard.cpp */
#include "DeckCard.h"
#include "../../shared/buttons/Button.h"
#include "../../shared/tag/Tag.h"
#include "../../shared/text/Text.h"
#include "../../shared/fonts/Font.h"
#include "../../shared/constants/Colors.h"
#include "../../shared/constants/MyDecksConstants.h"
#include "../../shared/plot/PlotThumbnail.h"
#include <string>

namespace {
    // All values are in "design pixels": they get multiplied by TextScale() when used.
    constexpr float CardRounding = 10.0f;
    constexpr float ThumbnailHeight = 76.0f;
    constexpr float PadX = 12.0f;
    constexpr float TagCenterY = 96.0f;
    constexpr float TitleCenterY = 125.0f;
    constexpr float DescCenterY = 144.0f;
    constexpr float InfoCenterY = 163.0f;
    constexpr float ButtonTop = 178.0f;
    constexpr float ButtonHeight = 30.0f;
    constexpr float ButtonGap = 6.0f;

    constexpr float TagScale = 0.46f;
    constexpr float TitleScale = 0.92f;
    constexpr float SmallTextScale = 0.57f;
    constexpr float ButtonTextScale = 0.68f;

    // Open / Edit / Export / Delete get different widths (relative numbers)
    constexpr float ButtonWeights[4] = { 57.0f, 42.0f, 50.0f, 40.0f };
}

DeckAction DeckCard(int index, const DeckData& deck, ImVec2 pos, ImVec2 size)
{
    const float k = TextScale();
    DeckAction action = DeckAction::None;

    ImGui::SetCursorPos(pos);
    ImGui::PushID(index);

    ImGui::PushStyleColor(ImGuiCol_ChildBg, Colors::White);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, CardRounding * k);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));

    ImGui::BeginChild("deck", size, ImGuiChildFlags_None,
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor();

    const float padX = PadX * k;
    const float textWidth = size.x - padX * 2.0f;

    // ---- Thumbnail ---------------------------------------------------------
    PlotThumbnail(ImVec2(0, 0), ImVec2(size.x, ThumbnailHeight * k), deck.plot, deck.tint,
                  CardRounding * k, ImDrawFlags_RoundCornersTop);

    // ---- Subject tag + "12 cards - 20 min" --------------------------------
    const ImVec2 tagSize = TagSize(deck.subject, TagScale);
    Tag(deck.subject, ImVec2(padX, TagCenterY * k - tagSize.y * 0.5f), TagStyle::Primary, TagScale);

    const std::string cards = std::to_string(deck.cards) + (deck.cards == 1 ? " card" : " cards");
    const std::string quick = cards + " \xC2\xB7 " + std::to_string(deck.minutes) + " min";
    Paragraph(quick, ImVec2(0, TagCenterY * k), padX + tagSize.x + 8.0f * k, 0.0f, Alignment::LEFT,
              Colors::Gray, 0.52f);

    // ---- Title, description, info line --------------------------------------
    Heading(FitText(deck.title, textWidth, TitleScale, Font::Bold),
            ImVec2(0, TitleCenterY * k), padX, TitleScale, Colors::PrimaryDarkColor);

    Paragraph(FitText(deck.description, textWidth, SmallTextScale),
              ImVec2(0, DescCenterY * k), padX, 0.0f, Alignment::LEFT, Colors::Gray, SmallTextScale);

    const std::string info = std::to_string(deck.decks) + (deck.decks == 1 ? " deck" : " decks") + " \xC2\xB7 " + cards
                           + " \xC2\xB7 Edited " + deck.edited;
    Paragraph(FitText(info, textWidth, 0.58f),
              ImVec2(0, InfoCenterY * k), padX, 0.0f, Alignment::LEFT,
              Colors::WithAlpha(Colors::Gray, 0.85f), 0.58f);

    // ---- Buttons ------------------------------------------------------------
    const float gap = ButtonGap * k;
    const float rowWidth = textWidth - gap * 3.0f;
    const float weightSum = ButtonWeights[0] + ButtonWeights[1] + ButtonWeights[2] + ButtonWeights[3];

    const char* labels[4] = { "Open", "Edit", "Export", "Delete" };
    const ButtonStyle styles[4] = { ButtonStyle::Primary, ButtonStyle::Soft, ButtonStyle::Neutral, ButtonStyle::Muted };
    const DeckAction actions[4] = { DeckAction::Open, DeckAction::Edit, DeckAction::Export, DeckAction::Delete };

    float x = padX;
    for (int i = 0; i < 4; i++)
    {
        const float w = rowWidth * ButtonWeights[i] / weightSum;
        ImGui::SetCursorPos(ImVec2(x, ButtonTop * k));
        if (Button(labels[i], styles[i], ImVec2(w, ButtonHeight * k), ButtonTextScale))
            action = actions[i];
        x += w + gap;
    }

    // ---- Thin outline around the card ---------------------------------------
    const ImVec2 wp = ImGui::GetWindowPos();
    ImGui::GetWindowDrawList()->AddRect(
        ImVec2(wp.x + 0.5f, wp.y + 0.5f),
        ImVec2(wp.x + size.x - 0.5f, wp.y + size.y - 0.5f),
        ImGui::ColorConvertFloat4ToU32(Colors::BorderColor),
        CardRounding * k, 0, 1.0f);

    ImGui::EndChild();
    ImGui::PopID();

    return action;
}
