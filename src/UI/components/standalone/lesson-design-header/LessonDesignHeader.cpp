/* LessonDesignHeader.cpp */

#include "LessonDesignHeader.h"
#include "../../../../router/router.h"
#include "../designer-widgets/DesignerWidgets.h"
#include "../../shared/constants/Constants.h"
#include "../../shared/constants/Colors.h"
#include "../../shared/fonts/Font.h"
#include "../../../screens/LessonDesigner/DesignerState.h"
#include "../../../actions/DeckActions.h"

using namespace UI;

namespace {
    inline const string MyCourses = "My courses";
    inline const string ChangesSaved = "All changes saved";
    inline const string ChangesUnsaved = "Unsaved changes";

    // Undo / redo share one rounded "pill" with two click areas.
    void UndoRedoButtons(ImVec2 pos, ImVec2 size) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 screen(ImGui::GetWindowPos().x + pos.x, ImGui::GetWindowPos().y + pos.y);

        dl->AddRectFilled(screen, ImVec2(screen.x + size.x, screen.y + size.y),
            ImGui::ColorConvertFloat4ToU32(Colors::Neutral), S(7.0f));

        const ImVec2 half(size.x * 0.5f, size.y);
        const bool enabled[2] = { CanUndo(), CanRedo() };

        for (int i = 0; i < 2; i++) {
            ImGui::SetCursorPos(ImVec2(pos.x + half.x * i, pos.y));
            ImGui::PushID(i);
            bool clicked = ImGui::InvisibleButton("##history", half);
            ImGui::PopID();

            if (enabled[i] && ImGui::IsItemHovered())
                ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

            ImVec4 color = enabled[i] ? Colors::PrimaryDarkColor : WithAlpha(Colors::Gray, 0.45f);
            const ImVec2 center(screen.x + half.x * (i + 0.5f), screen.y + size.y * 0.5f);
            DrawUndo(dl, center, size.y * 0.5f, ImGui::ColorConvertFloat4ToU32(color), i == 1);

            if (clicked && enabled[i]) {
                if (i == 0) Undo();
                else Redo();
            }
        }
    }
}

void LessonDesignHeader(ImVec2 size, float titlePosX) {
    DesignerState& state = Designer();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 origin = ImGui::GetWindowPos();
    const float centerY = size.y * 0.5f;

    // ---- "< My courses" ------------------------------------------------------
    {
        const float px = 12.0f;
        const ImVec2 textSize = MeasureText(MyCourses, Font::Medium, px);
        const float chevron = textSize.y * 0.55f;
        const float gap = S(8.0f);

        ImVec2 pos(S(24.0f), centerY - textSize.y * 0.5f);
        ImGui::SetCursorPos(pos);
        if (ImGui::InvisibleButton("##back", ImVec2(chevron + gap + textSize.x, textSize.y))) {
            // Save edits before leaving. If that fails, stay here so nothing is lost.
            CommitHistory(true);
            if (!state.unsaved || SaveDesignerCourse())
                GoToRoute(Screen::SCR_DECK_LIBRARY);
        }
        HandCursorIfHovered();

        const ImVec4 color = ImGui::IsItemHovered() ? Colors::PrimaryDarkColor : Colors::Gray;
        const ImVec2 screen(origin.x + pos.x, origin.y + pos.y);
        DrawChevronLeft(dl, ImVec2(screen.x + chevron * 0.5f, screen.y + textSize.y * 0.5f), chevron, ImGui::ColorConvertFloat4ToU32(color));
        DrawLabel(ImVec2(screen.x + chevron + gap, screen.y), MyCourses, px, Font::Medium, color);
    }

    // ---- Course title + save status ---------------------------------------
    const string& status = state.unsaved ? ChangesUnsaved : ChangesSaved;
    const ImVec2 statusSize = MeasureText(status, Font::Medium, 11.0f);
    const float buttonsW = S(64.0f + 62.0f + 92.0f + 92.0f + 100.0f + 40.0f + 28.0f);
    const string title = FitLabel(state.course.title, Font::Bold, 18.0f,
        size.x - buttonsW - titlePosX - statusSize.x - S(48.0f));
    const ImVec2 titleSize = MeasureText(title, Font::Bold, 18.0f);
    DrawLabel(ImVec2(origin.x + titlePosX, origin.y + centerY - titleSize.y * 0.5f),
        title, 18.0f, Font::Bold, Colors::PrimaryDarkColor);
    DrawLabel(ImVec2(origin.x + titlePosX + titleSize.x + S(28.0f), origin.y + centerY - statusSize.y * 0.5f),
        status, 11.0f, Font::Medium, state.unsaved ? Colors::Secondary : Colors::PrimaryLightColor);

    // ---- Right side buttons -----------------------------------------------
    const float h = S(34.0f);
    const float spacing = S(10.0f);
    const float wUndo = S(64.0f);
    const float wSave = S(62.0f);
    const float wPreview = S(92.0f);
    const float wExport = S(92.0f);
    const float wSettings = S(100.0f);

    float x = size.x - S(28.0f) - (wUndo + wSave + wPreview + wExport + wSettings + spacing * 4.0f);
    const float y = centerY - h * 0.5f;

    UndoRedoButtons(ImVec2(x, y), ImVec2(wUndo, h));
    x += wUndo + spacing;

    ImGui::SetCursorPos(ImVec2(x, y));
    if (FlatButton(Constants::BUTTON_SAVE.c_str(), ImVec2(wSave, h), ButtonKind::Neutral))
        SaveDesignerCourse();
    x += wSave + spacing;

    ImGui::SetCursorPos(ImVec2(x, y));
    if (FlatButton(Constants::BUTTON_PREVIEW.c_str(), ImVec2(wPreview, h), ButtonKind::Soft)) {
        PreviewDeckAction(0);
    }
    x += wPreview + spacing;

    ImGui::SetCursorPos(ImVec2(x, y));
    if (FlatButton("Export", ImVec2(wExport, h), ButtonKind::Primary)) {
        if (SaveDesignerCourse())
            ExportDeckAction(state.path);
    }
    x += wExport + spacing;

    ImGui::SetCursorPos(ImVec2(x, y));
    if (FlatButton("Settings", ImVec2(wSettings, h), ButtonKind::Neutral))
        SelectCourse();
}
