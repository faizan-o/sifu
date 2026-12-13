/* TopBar.cpp */
#include "TopBar.h"
#include "../../../actions/DeckActions.h"
#include "../../../components/shared/buttons/Button.h"
#include "../../../components/shared/icon/Icon.h"
#include "../../../components/shared/layout/Space.h"
#include "../../../components/shared/text/Text.h"
#include "../../../components/shared/constants/Colors.h"
#include "../../../components/shared/constants/MyDecksConstants.h"
#include "../../../components/standalone/designer-widgets/DesignerWidgets.h"
#include "../../../components/shared/fonts/Font.h"
#include "../../../../backend/storage/DeckStorage.h"
#include <algorithm>
#include <cctype>
#include <functional>
#include <imgui.h>
#include <string>
#include <vector>

namespace {
    struct CourseMatch
    {
        std::string title;
        std::string detail;             // "Made by you · 3 decks"
        std::function<void()> open;
    };

    std::string Lower(std::string s)
    {
        for (char& c : s)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    }

    // Courses with this text in their title: yours first, then imported ones.
    std::vector<CourseMatch> FindCourses(const std::string& text)
    {
        const std::string needle = Lower(text);
        std::vector<CourseMatch> out;
        const auto add = [&](const std::vector<StoredCourse>& courses, const char* origin, bool created)
        {
            for (const StoredCourse& stored : courses)
            {
                const std::string title = stored.course.title;
                if (Lower(title).find(needle) == std::string::npos)
                    continue;
                const int decks = DeckCount(stored.course);
                const std::string path = stored.path, id = stored.course.id;
                out.push_back({ title, std::string(origin) + " \xC2\xB7 " + std::to_string(decks) + (decks == 1 ? " deck" : " decks"),
                    [created, path, id]()
                    {
                        if (created) OpenCourseAction(path);       // in the designer
                        else         OpenCoursePathAction(id);     // its path
                    } });
            }
        };
        add(CreatedDecks(), "Made by you", true);
        add(StudyCourses(), "Imported", false);
        return out;
    }

    // The list under the search box. Returns the index of the clicked course or -1.
    int CourseResults(const std::vector<CourseMatch>& matches, ImVec2 pos, float width, bool& hovered)
    {
        const float rowH = UI::S(44.0f);
        const float pad = UI::S(6.0f);
        const int count = std::min<int>(static_cast<int>(matches.size()), 6);
        int clicked = -1;

        ImGui::SetNextWindowPos(pos);
        ImGui::SetNextWindowSize(ImVec2(width, rowH * std::max(count, 1) + pad * 2.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(pad, pad));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, UI::S(8.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
        ImGui::PushStyleColor(ImGuiCol_WindowBg, Colors::White);
        ImGui::PushStyleColor(ImGuiCol_Border, Colors::BorderColor);
        // Not focused when it appears, so typing goes on in the search box.
        ImGui::Begin("##course_results", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav);
        hovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float textW = width - pad * 2.0f - UI::S(20.0f);
        for (int i = 0; i < count; i++)
        {
            const ImVec2 p = ImGui::GetCursorScreenPos();
            const ImVec2 size(width - pad * 2.0f, rowH);
            ImGui::PushID(i);
            if (ImGui::InvisibleButton("##course", size))
                clicked = i;
            ImGui::PopID();
            UI::HandCursorIfHovered();
            if (ImGui::IsItemHovered())
                dl->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y),
                    ImGui::ColorConvertFloat4ToU32(Colors::PrimaryLightBackground), UI::S(6.0f));
            UI::DrawLabel(ImVec2(p.x + UI::S(10.0f), p.y + UI::S(6.0f)), UI::FitLabel(matches[i].title, Font::Medium, 13.0f, textW),
                13.0f, Font::Medium, Colors::PrimaryDarkColor);
            UI::DrawLabel(ImVec2(p.x + UI::S(10.0f), p.y + UI::S(25.0f)), UI::FitLabel(matches[i].detail, Font::Regular, 10.5f, textW),
                10.5f, Font::Regular, Colors::Gray);
        }
        if (count == 0)
        {
            const ImVec2 p = ImGui::GetCursorScreenPos();
            UI::DrawLabel(ImVec2(p.x + UI::S(10.0f), p.y + UI::S(14.0f)), "No course with that name",
                12.0f, Font::Regular, Colors::Gray);
        }

        ImGui::End();
        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(4);
        return clicked;
    }

    // Search box for courses: shows the matches while typing, Enter opens the
    // first one. Ctrl+K jumps into it.
    void SearchBox(float height)
    {
        static std::string text;
        static bool open = false;      // the list of matches is shown

        const float k = TextScale();
        const ImVec2 pos(25.0f * k, (height - 30.0f * k) * 0.5f);
        const ImVec2 size(382.0f * k, 30.0f * k);
        const ImVec2 a = ToScreen(pos);
        ImGui::GetWindowDrawList()->AddRectFilled(a, ImVec2(a.x + size.x, a.y + size.y),
            ImGui::ColorConvertFloat4ToU32(Colors::WindowBackground), 6.0f * k);
        Icon(IconType::Search, ImVec2(pos.x + 17.0f * k, pos.y + size.y * 0.5f), 10.0f * k, Colors::Gray);

        const float fieldH = 13.0f * k + 12.0f * k;
        ImGui::SetCursorPos(ImVec2(pos.x + 22.0f * k, pos.y + (size.y - fieldH) * 0.5f));
        if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_K))
            ImGui::SetKeyboardFocusHere();
        ImGui::PushStyleColor(ImGuiCol_NavCursor, ImVec4(0, 0, 0, 0));      // the whole box is outlined below
        UI::InlineTextField("##topsearch", text, size.x - 80.0f * k, "Search courses...");
        ImGui::PopStyleColor();
        if (ImGui::IsItemActive())
            ImGui::GetWindowDrawList()->AddRect(a, ImVec2(a.x + size.x, a.y + size.y),
                ImGui::ColorConvertFloat4ToU32(Colors::PrimaryLightColor), 6.0f * k, 0, 1.5f);
        const bool typing = ImGui::IsItemActive();
        const bool left = ImGui::IsItemDeactivated();
        const bool enter = left && (ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false));
        if (typing)
            open = !text.empty();
        if (left && ImGui::IsKeyPressed(ImGuiKey_Escape, false))
            open = false;

        Paragraph("Ctrl K", ImVec2(pos.x + size.x - 48.0f * k, pos.y + size.y * 0.5f), 0.0f, 0.0f,
                  Alignment::LEFT, Colors::Gray, 0.53f);

        if (!open)
            return;

        const std::vector<CourseMatch> matches = FindCourses(text);
        bool hovered = false;
        int chosen = CourseResults(matches, ImVec2(a.x, a.y + size.y + 6.0f * k), size.x, hovered);
        if (enter && !matches.empty())
            chosen = 0;

        if (chosen >= 0)
        {
            open = false;
            text.clear();
            matches[chosen].open();
        }
        else if (!typing && !hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        {
            open = false;                // clicked somewhere else
        }
    }
}

void TopBar()
{
    const float k = TextScale();
    const float width = ImGui::GetWindowSize().x;
    const float height = Constants::TopBarHeight * k;

    // white strip
    const ImVec2 wp = ImGui::GetWindowPos();
    ImGui::GetWindowDrawList()->AddRectFilled(
        wp, ImVec2(wp.x + width, wp.y + height),
        ImGui::ColorConvertFloat4ToU32(Colors::White));

    SearchBox(height);

    // "+ New course" on the right
    const ImVec2 buttonSize(122.0f * k, 30.0f * k);
    const float buttonX = width - 31.0f * k - buttonSize.x;

    // Everything is a file on this computer: there is no online sync.
    const std::string saved = "Saved locally";
    const float savedX = buttonX - 44.0f * k - TextSize(saved, 0.6f).x;
    ImGui::GetWindowDrawList()->AddCircleFilled(ToScreen(ImVec2(savedX - 9.0f * k, height * 0.5f)), 3.2f * k,
        ImGui::ColorConvertFloat4ToU32(Colors::PrimaryLightColor));
    Paragraph(saved, ImVec2(savedX, height * 0.5f), 0.0f, 0.0f, Alignment::LEFT, Colors::PrimaryLightColor, 0.6f);

    ImGui::SetCursorPos(ImVec2(buttonX, (height - buttonSize.y) * 0.5f));
    if (Button(Constants::NewDeckLabel.c_str(), ButtonStyle::Primary, buttonSize, 0.70f))
    {
        NewCourseAction();
    }
}
