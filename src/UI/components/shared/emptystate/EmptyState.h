/* EmptyState.h */
#pragma once

#include <string>
#include <utility>
#include <imgui.h>

// The texts and picture of an "empty" page, e.g. a library with nothing in it yet.
struct EmptyStateData {
    std::string imagePath;        // illustration shown at the top
    std::string title;            // big heading
    std::string subtitle;         // one line of explanation
    std::string primaryLabel;     // green button
    std::string secondaryLabel;   // pale green button
    std::string footnote;         // small text at the bottom

    EmptyStateData(std::string imagePath, std::string title, std::string subtitle,
                   std::string primaryLabel, std::string secondaryLabel, std::string footnote)
        : imagePath(std::move(imagePath)), title(std::move(title)), subtitle(std::move(subtitle)),
          primaryLabel(std::move(primaryLabel)), secondaryLabel(std::move(secondaryLabel)),
          footnote(std::move(footnote)) {}
};

enum class EmptyStateAction {
    None,
    Primary,
    Secondary
};

// A white rounded card with everything centered: picture, title, subtitle, two buttons, footnote.
// `pos` / `size` are window-local (top-left corner and size of the card).
// Returns which button was pressed this frame (None most of the time).
EmptyStateAction EmptyState(const EmptyStateData& data, ImVec2 pos, ImVec2 size);
