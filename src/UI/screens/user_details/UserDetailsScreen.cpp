/* UserDetailsScreen.cpp */

#include "UserDetailsScreen.h"
#include "../../components/shared/constants/MyDecksConstants.h"
#include "../../components/student/StudentWidgets.h"
#include "../../dialogs/Dialog.h"
#include "../../../backend/storage/Profile.h"
#include "../../../router/router.h"

using namespace Student;
using UI::ButtonKind;

namespace {
    std::string g_Name;
}

void UserDetailsScreen(GLFWwindow* window) {
    BeginLessonPage("UserDetails", window, Warm);

    Box(0, 0, 1100, 64, White, 0);
    Label(Constants::LogoText, 31, 32, 17.5f, Ink, Font::Bold);
    const bool back = Button("Back", 954, 18.5f, 111, 30, ButtonKind::Neutral);

    Box(300, 200, 500, 336, White, 12, true);
    Tag("WELCOME", 340, 238);
    Wrapped("What should we call you?", 340, 278, 420, 27.0f, Ink, Font::Bold, 2);
    Wrapped("We\xE2\x80\x99ll use your name to greet you. It is saved only on this computer.",
        340, 326, 420, 11.5f, Gray, nullptr, 2);

    Label("Your name", 340, 385, 10.0f, Ink, Font::Bold);
    if (ImGui::IsWindowAppearing())
        ImGui::SetKeyboardFocusHere();
    ImGui::SetCursorScreenPos(At(340, 398));
    ImGui::PushStyleColor(ImGuiCol_NavCursor, ImVec4(0, 0, 0, 0));      // the field has its own outline
    UI::TextField("##name", g_Name, 420 * CurrentPage().sx, "e.g. Ayesha Khan");
    ImGui::PopStyleColor();
    const bool enter = ImGui::IsItemDeactivated() &&
        (ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false));

    const bool valid = !CleanName(g_Name).empty();
    const bool next = Button("Continue", 340, 462, 420, 38, ButtonKind::Primary, true, valid);
    LabelCentered("You can change it later in Settings.", 550, 566, 9.0f, Gray);

    EndStudentPage();

    if (back)
        GoToRoute(Screen::SCR_ONBOARDING);
    else if (valid && (next || enter)) {
        StudentProfile profile = Profile();
        profile.name = g_Name;
        std::string error;
        // With a name set, the router shows the screen the student asked for.
        if (!SaveProfile(profile, error))
            ShowNotice("Your name was not saved", "You can go on, but we will ask again next time.\n" + error);
    }
}
