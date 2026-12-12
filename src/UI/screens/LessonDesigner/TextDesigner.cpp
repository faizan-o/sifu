/* TextDesigner.cpp
 *
 * Simple designer for explanation and animation cards: a heading and body text.
 */

#include "LessonDesigner.h"
#include "../../components/standalone/designer-widgets/DesignerWidgets.h"

#include <imgui.h>

using namespace UI;

void TextDesignerScreen(TCard& card) {
    const bool isAnimation = card.type == CardType::Animation;

    DesignerPageTitle(isAnimation ? "Animation" : "Text / explanation");
    BeginScrollArea(DesignerFooterHeight());
    BeginPanel("##text_panel");

    const float width = ImGui::GetContentRegionAvail().x;

    FieldLabel("Heading");
    TextField("##heading", card.heading, width, "Give this card a heading");
    Gap(10.0f);

    FieldLabel(isAnimation ? "What the animation shows" : "Body text");
    TextField("##body", card.body, width, "", 160.0f);

    if (isAnimation) {
        Gap(8.0f);
        Hint("Students see a moving ball under this text. Other animations are not built yet.");
    }
    else {
        Gap(4.0f);
        Hint("Start a line with \"Key idea:\" to show it in its own section.");
        Gap(10.0f);
        FieldLabel("Image \xC2\xB7 optional");
        TextField("##image", card.imagePath, width, "Path to a PNG or JPG file, e.g. assets/images/ramp.png");
        card.showImage = !card.imagePath.empty();
    }

    EndPanel();
    EndScrollArea();

    DesignerFooter("Preview card");
}
