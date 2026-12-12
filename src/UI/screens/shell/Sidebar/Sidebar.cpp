/* Sidebar.cpp */
#include "Sidebar.h"
#include "../../../../router/router.h"
#include "../../../components/shared/panel/Panel.h"
#include "../../../components/shared/navitem/NavItem.h"
#include "../../../components/shared/text/Text.h"
#include "../../../components/shared/fonts/Font.h"
#include "../../../components/shared/constants/Colors.h"
#include "../../../components/shared/constants/Constants.h"
#include "../../../components/shared/constants/MyDecksConstants.h"
#include "../../../components/shared/layout/Space.h"
#include "../../../dialogs/SettingsDialog.h"
#include "../../../../backend/storage/DeckStorage.h"
#include "../../../../backend/storage/Evaluator.h"
#include "../../../../backend/storage/Progress.h"
#include <algorithm>
#include <cctype>
#include <string>

namespace {
    // Which screen each sidebar entry opens.
    Screen ScreenFor(SidebarItem item) {
        switch (item) {
        case SidebarItem::DesignMode: return Screen::SCR_LESSON_DESIGNER;
        case SidebarItem::Dashboard:
        case SidebarItem::StudyMode:  return Screen::SCR_STUDY_MODE;
        case SidebarItem::Explore:    return Screen::SCR_EXPLORE_DECKS;
        case SidebarItem::Progress:   return Screen::SCR_PROGRESS;
        case SidebarItem::MyDecks:
        default:                      return Screen::SCR_DECK_LIBRARY;
        }
    }

    // The menu. To add or remove an entry, add or remove one line here (and one SidebarItem in Sidebar.h).
    struct NavEntry {
        const std::string* label;
        IconType icon;
        SidebarItem id;
    };

    const NavEntry kNav[] = {
        { &Constants::NavDashboard, IconType::Dashboard, SidebarItem::Dashboard  },
        { &Constants::NavMyDecks,   IconType::Decks,     SidebarItem::MyDecks    },
        { &Constants::NavExplore,   IconType::Explore,   SidebarItem::Explore    },
        { &Constants::NavDesign,    IconType::Design,    SidebarItem::DesignMode },
        { &Constants::NavStudy,     IconType::Study,     SidebarItem::StudyMode  },
        { &Constants::NavProgress,  IconType::Progress,  SidebarItem::Progress   },
        { &Constants::NavSettings,  IconType::Settings,  SidebarItem::Settings   },
    };

    // design pixels (multiplied by TextScale() when used)
    constexpr float NavTop = 152.0f;
    constexpr float NavTopCompact = 92.0f;
    constexpr float NavItemHeight = 33.0f;
    constexpr float NavItemStep = 39.0f;
    constexpr float UserBlockHeight = 80.0f;
    constexpr float GoalHeight = 77.0f;

    // Dark rounded box behind the workspace name and the weekly goal.
    void InfoBox(float x, float y, float w, float h)
    {
        const float k = TextScale();
        const ImVec2 a = ToScreen(ImVec2(x, y));
        ImGui::GetWindowDrawList()->AddRectFilled(a, ImVec2(a.x + w, a.y + h),
            ImGui::ColorConvertFloat4ToU32(Colors::WithAlpha(Colors::White, 0.09f)), 7.0f * k);
    }

    // The course being taken and its number of decks, or your own decks.
    void WorkspaceBox(float x, float y, float w)
    {
        const float k = TextScale();
        std::string title = "My workspace";
        int decks = static_cast<int>(CreatedDecks().size());
        if (!CoursesInProgress().empty())
        {
            if (const StoredCourse* taken = FindStudyCourse(CoursesInProgress().back()))
            {
                title = taken->course.title;
                decks = DeckCount(taken->course);
            }
        }

        InfoBox(x, y, w, 49.0f * k);
        const float textW = w - 24.0f * k;
        Heading(FitText(title, textW, 0.72f, Font::Bold), ImVec2(x, y + 17.0f * k), 12.0f * k, 0.72f, Colors::White);
        Paragraph(std::to_string(decks) + (decks == 1 ? " deck" : " decks") + " \xC2\xB7 Personal workspace",
            ImVec2(x, y + 33.0f * k), 12.0f * k, 0.0f, Alignment::LEFT, Colors::WithAlpha(Colors::White, 0.6f), 0.5f);
    }

    std::string HoursMinutes(int minutes)
    {
        if (minutes < 60)
            return std::to_string(minutes) + "m";
        return std::to_string(minutes / 60) + "h" + (minutes % 60 == 0 ? "" : " " + std::to_string(minutes % 60) + "m");
    }

    void WeeklyGoalBox(float x, float y, float w)
    {
        const float k = TextScale();
        const int studied = static_cast<int>(SecondsStudiedThisWeek() / 60.0);
        const int goal = std::max(1, Profile().weeklyGoalMinutes);

        InfoBox(x, y, w, GoalHeight * k);
        Heading("Your weekly goal", ImVec2(x, y + 20.0f * k), 11.0f * k, 0.63f, Colors::White);
        Paragraph(HoursMinutes(studied) + " of " + HoursMinutes(goal) + " studied", ImVec2(x, y + 39.0f * k),
            11.0f * k, 0.0f, Alignment::LEFT, Colors::WithAlpha(Colors::White, 0.65f), 0.53f);

        const ImVec2 a = ToScreen(ImVec2(x + 11.0f * k, y + 58.0f * k));
        const float barW = w - 22.0f * k;
        const float part = std::min(1.0f, static_cast<float>(studied) / goal);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(a, ImVec2(a.x + barW, a.y + 4.0f * k),
            ImGui::ColorConvertFloat4ToU32(Colors::WithAlpha(Colors::White, 0.22f)), 2.0f * k);
        if (part > 0.0f)
            dl->AddRectFilled(a, ImVec2(a.x + barW * part, a.y + 4.0f * k),
                ImGui::ColorConvertFloat4ToU32(Colors::Secondary), 2.0f * k);
    }

    // "Maya Chen" -> "MC"
    std::string Initials(const std::string& name)
    {
        std::string out;
        for (size_t i = 0; i < name.size() && out.size() < 2; i++)
            if (name[i] != ' ' && (i == 0 || name[i - 1] == ' ') && static_cast<unsigned char>(name[i]) < 128)
                out += static_cast<char>(std::toupper(static_cast<unsigned char>(name[i])));
        return out.empty() ? "?" : out;
    }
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

    if (!compact)
        WorkspaceBox(12.0f * k, 81.0f * k, width - 24.0f * k);

    // ---- Menu --------------------------------------------------------------------
    const float itemPadX = (compact ? 10.0f : 12.0f) * k;
    const ImVec2 itemSize(width - itemPadX * 2.0f, NavItemHeight * k);
    const float navTop = compact ? NavTopCompact : NavTop;
    int row = 0;
    for (const NavEntry& entry : kNav)
    {
        const ImVec2 itemPos(itemPadX, (navTop + NavItemStep * row) * k);
        if (NavItem(entry.label->c_str(), entry.icon, entry.id == active, compact, itemPos, itemSize))
        {
            if (entry.id == SidebarItem::Settings)
                OpenSettings();
            else
                GoToRoute(ScreenFor(entry.id));
        }
        row++;
    }
    const float navBottom = (navTop + NavItemStep * (row - 1) + NavItemHeight) * k;

    // ---- User (pinned to the bottom; the window scrolls if it is too short for everything) ----
    const float blockH = UserBlockHeight * k;
    const float goalSpace = compact ? 0.0f : (GoalHeight + 21.0f) * k;
    const float blockTop = std::max(height - blockH, navBottom + 24.0f * k + goalSpace);
    if (!compact)
        WeeklyGoalBox(12.0f * k, blockTop - goalSpace, width - 24.0f * k);

    if (compact)
    {
        const float radius = 15.0f * k;
        const ImVec2 center(width * 0.5f, blockTop + blockH - 42.0f * k);
        dl->AddCircleFilled(ToScreen(center), radius, ImGui::ColorConvertFloat4ToU32(Colors::PrimaryLightColor));

        const std::string initials = Initials(Profile().name);
        const float w = HeadingSize(initials, 0.62f).x;
        Heading(initials, ImVec2(center.x - w * 0.5f, center.y), 0.0f, 0.62f, white);
    }
    else
    {
        Heading(FitText(Profile().name, width - padX * 2.0f, 0.72f, Font::Bold), ImVec2(0, blockTop + blockH - 59.0f * k), padX, 0.72f, white);
        Paragraph(FitText(Profile().about, width - padX * 2.0f, 0.58f), ImVec2(0, blockTop + blockH - 42.0f * k), padX, 0.0f, Alignment::LEFT,
                  Colors::WithAlpha(white, 0.65f), 0.58f);
    }

    // Tells ImGui how tall the content is (this is what makes scrolling possible when needed).
    ImGui::SetCursorPos(ImVec2(0, blockTop + blockH - 2.0f));
    ImGui::Dummy(ImVec2(1, 1));

    EndPanel();
}
