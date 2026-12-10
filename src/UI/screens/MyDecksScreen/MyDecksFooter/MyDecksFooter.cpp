/* MyDecksFooter.cpp */
#include "MyDecksFooter.h"
#include "../../../components/shared/pagination/Pagination.h"
#include "../../../components/shared/text/Text.h"
#include "../../../components/shared/constants/Colors.h"
#include "../../../components/shared/constants/MyDecksConstants.h"
#include "../../../data/DeckData.h"
#include <imgui.h>
#include <string>

void MyDecksFooter()
{
    // Page currently shown. Only remembered here for now; real paging needs storage.
    static int page = 1;

    const float k = TextScale();
    const ImVec2 start = ImGui::GetCursorPos();
    const float availX = ImGui::GetContentRegionAvail().x;
    const float padX = Constants::BodyPaddingX * k;
    const float centerY = start.y + 44.0f * k;

    const std::string summary = std::to_string(MockDecks().size()) + " of " +
                                std::to_string(Constants::TotalDeckCount) + " decks";
    Paragraph(summary, ImVec2(start.x, centerY), padX, 0.0f, Alignment::LEFT, Colors::Gray, 0.63f);

    page = Pagination(ImVec2(start.x + availX - padX, centerY), page, Constants::PageCount, 0.66f);

    // reserve the space of this section
    ImGui::SetCursorPos(start);
    ImGui::Dummy(ImVec2(availX, Constants::DecksFooterHeight * k));
}
