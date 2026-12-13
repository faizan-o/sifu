/* CardImageField.cpp
 *
 * Adds, replaces and removes the image of a card. The image itself is stored in
 * the course, not where it is on this computer.
 */

#include "LessonDesigner.h"
#include "DesignerState.h"
#include "../../components/standalone/designer-widgets/DesignerWidgets.h"
#include "../../components/shared/constants/Colors.h"
#include "../../components/shared/fonts/Font.h"
#include "../../components/shared/image/CourseImage.h"
#include "../../dialogs/Dialog.h"
#include "../../dialogs/FileDialog.h"
#include "../../../backend/storage/CourseImages.h"

#include <imgui.h>

using namespace UI;

bool CardHasImage(const TCard& card) { return card.showImage && !card.imagePath.empty(); }

void PickCardImage(TCard& card) {
    string file, name, error;
    if (!PickImageFile(file))
        return;
    if (!AddImage(Designer().course, file, name, error)) {
        ShowNotice("The image was not added", error);
        return;
    }
    card.imagePath = name;
    card.showImage = true;
}

void CardImageField(TCard& card, const char* label) {
    FieldLabel(label);

    if (!CardHasImage(card)) {
        if (FlatButton("+ Add image", ImVec2(S(120.0f), S(36.0f)), ButtonKind::Neutral))
            PickCardImage(card);
        Gap(4.0f);
        Hint(("PNG, JPG, BMP or GIF, up to " + std::to_string(MaxImageMegabytes) +
            " MB. It is saved inside the course, so it is there for everyone you share it with.").c_str());
        return;
    }

    // What students will see
    const ImVec2 start = ImGui::GetCursorScreenPos();
    const ImVec2 size(ImGui::GetContentRegionAvail().x, S(200.0f));
    ImGui::GetWindowDrawList()->AddRectFilled(start, ImVec2(start.x + size.x, start.y + size.y),
        ImGui::ColorConvertFloat4ToU32(Colors::PrimaryLightBackground), S(8.0f));
    if (!DrawCourseImage(Designer().course.assets, card.imagePath, size)) {
        const string text = "This image cannot be shown. Replace it with another one.";
        const ImVec2 textSize = MeasureText(text, Font::Regular, 12.0f);
        DrawLabel(ImVec2(start.x + (size.x - textSize.x) * 0.5f, start.y + (size.y - textSize.y) * 0.5f),
            text, 12.0f, Font::Regular, Colors::Gray);
        ImGui::SetCursorScreenPos(start);
        ImGui::Dummy(size);
    }
    Gap(6.0f);

    const bool replace = FlatButton("Replace image", ImVec2(S(130.0f), S(34.0f)), ButtonKind::Neutral);
    ImGui::SameLine(0.0f, S(10.0f));
    const bool remove = FlatButton("Remove image", ImVec2(S(130.0f), S(34.0f)), ButtonKind::Neutral);

    if (replace) {
        PickCardImage(card);
    }
    else if (remove) {
        card.imagePath.clear();
        card.showImage = false;
    }
}
