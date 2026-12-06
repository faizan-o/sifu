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
        Hint("Animation playback is not built yet. Describe the motion here so it can be added later.");
    }

    EndPanel();
    EndScrollArea();

    DesignerFooter("Preview card");
}
