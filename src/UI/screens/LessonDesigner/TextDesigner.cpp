/* TextDesigner.cpp
 *
 * Simple designer for explanation cards: a heading, and a description, an
 * image or both.
 */

#include "LessonDesigner.h"
#include "../../components/standalone/designer-widgets/DesignerWidgets.h"

#include <imgui.h>

using namespace UI;

void TextDesignerScreen(TCard& card) {
    DesignerPageTitle("Text / explanation");
    BeginScrollArea(DesignerFooterHeight());
    BeginPanel("##text_panel");

    const float width = ImGui::GetContentRegionAvail().x;

    FieldLabel("Heading");
    TextField("##heading", card.heading, width, "Give this card a heading");
    Gap(10.0f);

    FieldLabel("Description \xC2\xB7 optional");
    TextField("##body", card.body, width, "", 160.0f);

    Gap(4.0f);
    Hint("Start a line with \"Key idea:\" to show it in its own section.");
    Gap(10.0f);
    CardImageField(card, "Image \xC2\xB7 optional");
    Gap(4.0f);
    Hint("Use a description, an image, or both. Students see the image below the description.");

    EndPanel();
    EndScrollArea();

    DesignerFooter("Preview card");
}
