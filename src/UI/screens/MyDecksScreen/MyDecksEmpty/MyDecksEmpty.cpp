/* MyDecksEmpty.cpp */
#include "MyDecksEmpty.h"
#include "../../../components/shared/emptystate/EmptyState.h"
#include "../../../components/shared/text/Text.h"
#include "../../../components/shared/constants/MyDecksConstants.h"
#include <imgui.h>

void MyDecksEmpty()
{
    const float k = TextScale();
    const ImVec2 start = ImGui::GetCursorPos();
    const float availX = ImGui::GetContentRegionAvail().x;
    const float padX = Constants::BodyPaddingX * k;

    const EmptyStateData data(
        Constants::EmptyLibraryImage,
        Constants::EmptyLibraryTitle,
        Constants::EmptyLibrarySubtitle,
        Constants::EmptyLibraryCreate,
        Constants::EmptyLibraryImport,
        Constants::EmptyLibraryNote
    );

    const ImVec2 size(availX - padX * 2.0f, Constants::EmptyLibraryHeight * k);

    switch (EmptyState(data, ImVec2(start.x + padX, start.y), size))
    {
    case EmptyStateAction::Primary:   /* TODO: create the first deck (needs storage, not built yet) */ break;
    case EmptyStateAction::Secondary: /* TODO: import a deck (needs storage, not built yet)          */ break;
    case EmptyStateAction::None:      break;
    }

    // reserve the space of this section
    ImGui::SetCursorPos(start);
    ImGui::Dummy(ImVec2(availX, size.y + Constants::EmptyLibraryBottomGap * k));
}
