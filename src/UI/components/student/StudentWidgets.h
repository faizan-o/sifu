/* StudentWidgets.h
 *
 * Shared by the student screens. Positions and sizes are in "design pixels" of
 * the page: 959 x 789 next to the sidebar (BeginStudentPage) or 1100 x 800 for
 * the full window (BeginLessonPage). Text sizes are the font sizes of the design.
 */
#pragma once

#include <imgui.h>
#include <string>

#include "../shared/constants/Colors.h"
#include "../shared/fonts/Font.h"
#include "../shared/plot/PlotThumbnail.h"
#include "../standalone/designer-widgets/DesignerWidgets.h"
#include "../../screens/shell/Sidebar/Sidebar.h"
#include "../../../backend/storage/Profile.h"
#include "../../../backend/storage/Progress.h"

namespace Student {
    inline constexpr ImVec4 Teal  = Colors::PrimaryLightColor;
    inline constexpr ImVec4 Ink   = Colors::PrimaryDarkColor;
    inline constexpr ImVec4 Gray  = Colors::Gray;
    inline constexpr ImVec4 White = Colors::White;
    inline constexpr ImVec4 Mint  = Colors::PrimaryLightBackground;
    inline constexpr ImVec4 Cream = Colors::SecondaryLightBackground;
    inline constexpr ImVec4 Amber = Colors::Secondary;
    inline constexpr ImVec4 Warm  = Colors::WindowBackground;
    inline constexpr ImVec4 Track = ImVec4(0.89f, 0.90f, 0.87f, 1.0f);    // empty part of a progress bar

    inline const char* const Dot = " \xC2\xB7 ";

    // Scale factors of the page being drawn.
    struct Page {
        float sx = 1.0f;
        float sy = 1.0f;
    };
    const Page& CurrentPage();

    // Sidebar, top bar and an empty page. Always pair with EndStudentPage().
    void BeginStudentPage(const char* name, GLFWwindow* window, SidebarItem active);
    void EndStudentPage();

    // The whole window, without sidebar. Always pair with EndStudentPage().
    void BeginLessonPage(const char* name, GLFWwindow* window, ImVec4 background);

    // ---- Drawing ---------------------------------------------------------------

    ImVec2 At(float x, float y);       // page position -> screen position

    void Box(float x, float y, float w, float h, ImVec4 color, float rounding,
             bool border = false, ImDrawFlags corners = ImDrawFlags_None);
    void ProgressBar(float x, float y, float w, float percent, ImVec4 track = Track, float h = 5.0f);

    // One line of text, vertically centred on `y`. With a `maxWidth` it is cut
    // short and ends in "...".
    void Label(const std::string& text, float x, float y, float px, ImVec4 color,
               ImFont* font = nullptr, float maxWidth = 0.0f);
    void LabelCentered(const std::string& text, float x, float y, float px, ImVec4 color,
                       ImFont* font = nullptr, float maxWidth = 0.0f);
    void LabelRight(const std::string& text, float x, float y, float px, ImVec4 color, ImFont* font = nullptr);
    float LabelWidth(const std::string& text, float px, ImFont* font = nullptr);

    // Several lines, starting at the top `y`. At most `maxLines`, returns the height used.
    float Wrapped(const std::string& text, float x, float y, float w, float px, ImVec4 color,
                  ImFont* font = nullptr, int maxLines = 99);

    float WrappedHeight(const std::string& text, float w, float px, ImFont* font = nullptr);

    // Small mint label, "KEY IDEA". Returns its width.
    float Tag(const std::string& text, float x, float y, float w = 0.0f, float h = 20.0f);

    bool Button(const char* label, float x, float y, float w, float h, UI::ButtonKind kind,
                bool arrow = false, bool enabled = true);
    // Call while something is dragged: scrolls the window when the mouse is at its top or bottom.
    void ScrollWhileDragging();
    // Text button that ends at `right`.
    bool Link(const char* label, float right, float y, bool arrow);

    // Page title, the line under it, and optionally "Import course". True when that was pressed.
    bool PageHeader(const char* title, const std::string& text, bool importButton);

    // ---- Lessons ---------------------------------------------------------------

    // The tile of one course (287 x 238). True when its button was pressed.
    bool CourseCard(const TCourse& course, float x, float y);

    // "Programming Fundamentals  /  Basics": the course and module a deck is in.
    // Only the course when both have the same title.
    std::string DeckPlace(const Lesson& lesson);
    std::string LessonSubject(const Lesson& lesson);
    PlotKind LessonPlot(const Lesson& lesson);

    // "Recently completed: Loops 90% | ..."
    void RecentlyCompleted(float y);

    // The path of a thrown ball on a grid, with the ball at `t` (0 to 1).
    void MotionPlot(float x, float y, float w, float h, float t, bool arrows);

    std::string PercentText(int percent);               // "86%", or a dash for -1
    std::string Count(int n, const char* one, const char* many);
    std::string DayLabel(const std::string& date);      // "Today", "Yesterday", "Nov 15"
}
