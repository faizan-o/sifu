/* MyDecksScreen.cpp */
#include "MyDecksScreen.h"
#include "../shell/Sidebar/Sidebar.h"
#include "../shell/TopBar/TopBar.h"
#include "MyDecksHeader/MyDecksHeader.h"
#include "MyDecksEmpty/MyDecksEmpty.h"
#include "MyDecksGrid/MyDecksGrid.h"
#include "MyDecksFooter/MyDecksFooter.h"
#include "../../components/shared/panel/Panel.h"
#include "../../components/shared/text/Text.h"
#include "../../components/shared/constants/Colors.h"
#include "../../components/shared/constants/MyDecksConstants.h"
#include "../../data/DeckData.h"
#include <algorithm>

MyDecksScreen::MyDecksScreen(GLFWwindow* window)
{
    int winW, winH;
    glfwGetWindowSize(window, &winW, &winH);

    // Window 1: sidebar (scrollable, icons only when the window is narrow)
    Sidebar(window, SidebarItem::MyDecks);

    // Window 2: everything to the right of the sidebar
    const float k = TextScale();
    const float sidebarW = SidebarWidth(window);
    const float contentW = static_cast<float>(winW) - sidebarW;
    const float contentH = static_cast<float>(winH);
    const float topBarH = Constants::TopBarHeight * k;

    BeginPanel("Fractal - My courses", ImVec2(sidebarW, 0), ImVec2(contentW, contentH),
               Colors::WindowBackground, false);

    TopBar();

    // The page under the top bar scrolls on its own, so the top bar always stays visible.
    ImGui::SetCursorPos(ImVec2(0, topBarH));
    ImGui::BeginChild("##MyDecksBody", ImVec2(contentW, contentH - topBarH));

    MyDecksHeader();

    // Kept while the app runs; moves back if courses were deleted from the last page.
    static int page = 1;
    page = std::clamp(page, 1, MyDecksPageCount());

    if (MyDecks().empty())
    {
        MyDecksEmpty();         // nothing created yet: welcome panel
    }
    else
    {
        MyDecksGrid(page);          // one card per course
        MyDecksFooter(page);        // "6 of 24 courses" + page switcher
    }

    ImGui::EndChild();

    EndPanel();
}
