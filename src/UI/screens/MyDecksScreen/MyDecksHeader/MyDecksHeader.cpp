/* MyDecksHeader.cpp */
#include "MyDecksHeader.h"
#include "../../../components/shared/buttons/Button.h"
#include "../../../components/shared/text/Text.h"
#include "../../../components/shared/constants/Colors.h"
#include "../../../components/shared/constants/MyDecksConstants.h"
#include <imgui.h>

void MyDecksHeader()
{
    const float k = TextScale();
    const ImVec2 start = ImGui::GetCursorPos();
    const float availX = ImGui::GetContentRegionAvail().x;
    const ImVec2 size(availX, Constants::DecksHeaderHeight * k);
    const float padX = Constants::BodyPaddingX * k;

    // ---- Title + subtitle (left) ----------------------------------------
    Heading(Constants::MyDecksTitle, ImVec2(start.x, start.y + 41.0f * k), padX, 1.55f, Colors::PrimaryDarkColor);
    Paragraph(Constants::MyDecksSubtitle, ImVec2(start.x, start.y + 65.0f * k), padX, 0.0f,
              Alignment::LEFT, Colors::Gray, 0.71f);

    // ---- Buttons (right) ---------------------------------------------------
    const float buttonH = 31.0f * k;
    const float gap = 10.0f * k;
    const ImVec2 createSize(134.0f * k, buttonH);
    const ImVec2 importSize(119.0f * k, buttonH);
    const float y = start.y + 43.0f * k - buttonH * 0.5f;

    float x = start.x + availX - padX - createSize.x;
    ImGui::SetCursorPos(ImVec2(x, y));
    if (Button(Constants::CreateDeckLabel.c_str(), ButtonStyle::Primary, createSize, 0.68f))
    {
        // TODO: create a deck (needs storage, not built yet)
    }

    x -= gap + importSize.x;
    ImGui::SetCursorPos(ImVec2(x, y));
    if (Button(Constants::ImportDeckLabel.c_str(), ButtonStyle::White, importSize, 0.68f))
    {
        // TODO: import a deck file (needs storage, not built yet)
    }

    // reserve the space of this section
    ImGui::SetCursorPos(start);
    ImGui::Dummy(size);
}
