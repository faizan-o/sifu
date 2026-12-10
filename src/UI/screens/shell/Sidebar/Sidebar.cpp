/* Sidebar.cpp */
#include "Sidebar.h"
#include "../../../components/shared/panel/Panel.h"
#include "../../../components/shared/navitem/NavItem.h"
#include "../../../components/shared/text/Text.h"
#include "../../../components/shared/fonts/Font.h"
#include "../../../components/shared/constants/Colors.h"
#include "../../../components/shared/constants/Constants.h"
#include "../../../components/shared/constants/MyDecksConstants.h"
#include "../../../components/shared/layout/Space.h"
#include <algorithm>
#include <string>

namespace {
    // The menu. To add or remove an entry, add or remove one line here (and one SidebarItem in Sidebar.h).
    struct NavEntry {
        const std::string* label;
        IconType icon;
        SidebarItem id;
    };

    const NavEntry kNav[] = {
        { &Constants::NavMyDecks, IconType::Decks,  SidebarItem::MyDecks    },
        { &Constants::NavDesign,  IconType::Design, SidebarItem::DesignMode },
        { &Constants::NavStudy,   IconType::Study,  SidebarItem::StudyMode  },
    };

    // design pixels (multiplied by TextScale() when used)
    constexpr float NavTop = 92.0f;
    constexpr float NavItemHeight = 34.0f;
    constexpr float NavItemStep = 40.0f;
    constexpr float UserBlockHeight = 80.0f;
}

bool SidebarIsCompact(GLFWwindow* window)
{
    int w, h;
    glfwGetWindowSize(window, &w, &h);
    return static_cast<float>(w) < Constants::SidebarCompactBreakpoint;
}

float SidebarWidth(GLFWwindow* window)
{
    const float design = SidebarIsCompact(window) ? Constants::SidebarCompactWidth : Constants::SidebarWidth;
    return design * TextScale();
}

void Sidebar(GLFWwindow* window, SidebarItem active)
{
    int winW, winH;
    glfwGetWindowSize(window, &winW, &winH);

    const float k = TextScale();
    const bool compact = SidebarIsCompact(window);
    const float width = SidebarWidth(window);
    const float height = static_cast<float>(winH);
    const float padX = (compact ? 10.0f : 14.0f) * k;
    const ImVec4 white = Colors::White;

    // Window 1 of 2: scrollable, dark green, slim light scrollbar
    BeginPanel("LumenLearn - Sidebar", ImVec2(0, 0), ImVec2(width, height),
               Colors::PrimaryDarkColor, true, Colors::WithAlpha(white, 0.30f));

    ImDrawList* dl = ImGui::GetWindowDrawList();

    // ---- Logo -----------------------------------------------------------------
    if (compact)
    {
        const float tile = 36.0f * k;
        const ImVec2 a = ToScreen(ImVec2(width * 0.5f - tile * 0.5f, 38.0f * k - tile * 0.5f));
        dl->AddRectFilled(a, ImVec2(a.x + tile, a.y + tile), ImGui::ColorConvertFloat4ToU32(Colors::WithAlpha(white, 0.12f)), 10.0f * k);

        const float letterW = HeadingSize(Constants::LogoShort, 1.2f).x;
        Heading(Constants::LogoShort, ImVec2(width * 0.5f - letterW * 0.5f, 38.0f * k), 0.0f, 1.2f, white);
    }
    else
    {
        Heading(Constants::LogoText, ImVec2(0, 38.0f * k), padX, 1.2f, white);
        Paragraph(Constants::LogoTagLine, ImVec2(0, 57.0f * k), padX, 0.0f, Alignment::LEFT,
                  Colors::WithAlpha(white, 0.65f), 0.56f);
    }

    // ---- Menu --------------------------------------------------------------------
    const float itemPadX = (compact ? 10.0f : 12.0f) * k;
    const ImVec2 itemSize(width - itemPadX * 2.0f, NavItemHeight * k);
    int row = 0;
    for (const NavEntry& entry : kNav)
    {
        const ImVec2 itemPos(itemPadX, (NavTop + NavItemStep * row) * k);
        if (NavItem(entry.label->c_str(), entry.icon, entry.id == active, compact, itemPos, itemSize))
        {
            // TODO: only "My lesson" exists so far; open the other pages once they are built.
        }
        row++;
    }
    const float navBottom = (NavTop + NavItemStep * (row - 1) + NavItemHeight) * k;

    // ---- User (pinned to the bottom; the window scrolls if it is too short for everything) ----
    const float blockH = UserBlockHeight * k;
    const float blockTop = std::max(height - blockH, navBottom + 24.0f * k);

    if (compact)
    {
        const float radius = 15.0f * k;
        const ImVec2 center(width * 0.5f, blockTop + blockH - 42.0f * k);
        dl->AddCircleFilled(ToScreen(center), radius, ImGui::ColorConvertFloat4ToU32(Colors::PrimaryLightColor));

        const float w = HeadingSize(Constants::UserInitials, 0.62f).x;
        Heading(Constants::UserInitials, ImVec2(center.x - w * 0.5f, center.y), 0.0f, 0.62f, white);
    }
    else
    {
        Heading(Constants::UserName, ImVec2(0, blockTop + blockH - 59.0f * k), padX, 0.72f, white);
        Paragraph(Constants::UserInfo, ImVec2(0, blockTop + blockH - 42.0f * k), padX, 0.0f, Alignment::LEFT,
                  Colors::WithAlpha(white, 0.65f), 0.58f);
    }

    // Tells ImGui how tall the content is (this is what makes scrolling possible when needed).
    ImGui::SetCursorPos(ImVec2(0, blockTop + blockH - 2.0f));
    ImGui::Dummy(ImVec2(1, 1));

    EndPanel();
}
