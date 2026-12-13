/* StudentWidgets.cpp */

#include "StudentWidgets.h"
#include "../shared/layout/Space.h"
#include "../shared/panel/Panel.h"
#include "../shared/text/Text.h"
#include "../../screens/shell/TopBar/TopBar.h"
#include "../../../backend/storage/DeckStorage.h"

#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

using std::string;

namespace Student {
    namespace {
        Page g_Page;

        ImU32 Col(ImVec4 c) { return ImGui::ColorConvertFloat4ToU32(c); }

        ImFont* OrRegular(ImFont* font) { return font ? font : Font::Regular; }

        // ImGui sizes a font by its line height, the design by its em square. This
        // is how much higher a line of Inter is.
        constexpr float LineHeight = 1.21f;

        // FitText wants a scale of the 18 px font the app loads.
        string Fit(const string& text, float px, ImFont* font, float maxWidth) {
            return maxWidth > 0.0f ? FitText(text, maxWidth * g_Page.sx, px * LineHeight / 18.0f, font) : text;
        }

        // Height of one line of a longer text, in page units.
        float LineStep(float px) { return UI::S(px * 1.27f) / g_Page.sy; }

        std::vector<string> WrapLines(const string& text, float w, float px, ImFont* font) {
            std::vector<string> lines;
            const char* start = text.c_str();
            const char* const end = start + text.size();
            UI::PushFontPx(OrRegular(font), px * LineHeight);
            while (start < end) {
                const char* lineEnd = std::find(start, end, '\n');
                const char* stop = ImGui::GetFont()->CalcWordWrapPosition(ImGui::GetFontSize(), start, lineEnd, w * g_Page.sx);
                if (stop == start && start < lineEnd)
                    stop = start + 1;
                lines.emplace_back(start, stop);
                start = stop;
                if (start < lineEnd) {
                    while (start < lineEnd && *start == ' ') start++;
                }
                else if (start < end) {
                    start++;        // the line break itself
                }
            }
            UI::PopFontPx();
            return lines;
        }
    }

    const Page& CurrentPage() { return g_Page; }

    void BeginStudentPage(const char* name, GLFWwindow* window, SidebarItem active) {
        int width, height;
        glfwGetWindowSize(window, &width, &height);

        Sidebar(window, active);

        const float left = SidebarWidth(window);
        const ImVec2 size((float)width - left, (float)height);
        BeginPanel(name, ImVec2(left, 0.0f), size, Colors::WindowBackground, false);
        TopBar();

        g_Page.sx = size.x / 959.0f;
        g_Page.sy = size.y / 789.0f;
    }

    void BeginLessonPage(const char* name, GLFWwindow* window, ImVec4 background) {
        int width, height;
        glfwGetWindowSize(window, &width, &height);
        BeginPanel(name, ImVec2(0.0f, 0.0f), ImVec2((float)width, (float)height), background, false);
        g_Page.sx = width / 1100.0f;
        g_Page.sy = height / 800.0f;
    }

    void EndStudentPage() { EndPanel(); }

    // ---- Drawing ---------------------------------------------------------------

    ImVec2 At(float x, float y) { return ToScreen(ImVec2(x * g_Page.sx, y * g_Page.sy)); }

    void Box(float x, float y, float w, float h, ImVec4 color, float rounding, bool border, ImDrawFlags corners) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 a = At(x, y);
        const ImVec2 b(a.x + w * g_Page.sx, a.y + h * g_Page.sy);
        dl->AddRectFilled(a, b, Col(color), UI::S(rounding), corners);
        if (border)
            dl->AddRect(a, b, Col(Colors::BorderColor), UI::S(rounding), corners);
    }

    void ProgressBar(float x, float y, float w, float percent, ImVec4 track, float h) {
        Box(x, y, w, h, track, h * 0.5f);
        if (percent > 0.0f)
            Box(x, y, std::max(h, w * std::min(percent, 100.0f) / 100.0f), h, Teal, h * 0.5f);
    }

    void Label(const string& text, float x, float y, float px, ImVec4 color, ImFont* font, float maxWidth) {
        font = OrRegular(font);
        const string fitted = Fit(text, px, font, maxWidth);
        const ImVec2 p = At(x, y);
        const float size = px * LineHeight;
        UI::DrawLabel(ImVec2(p.x, p.y - UI::S(size) * 0.5f), fitted, size, font, color);
    }

    void LabelCentered(const string& text, float x, float y, float px, ImVec4 color, ImFont* font, float maxWidth) {
        const string fitted = Fit(text, px, OrRegular(font), maxWidth);
        Label(fitted, x - LabelWidth(fitted, px, font) * 0.5f, y, px, color, font);
    }

    void LabelRight(const string& text, float x, float y, float px, ImVec4 color, ImFont* font) {
        Label(text, x - LabelWidth(text, px, font), y, px, color, font);
    }

    float LabelWidth(const string& text, float px, ImFont* font) {
        return UI::MeasureText(text, OrRegular(font), px * LineHeight).x / g_Page.sx;
    }

    float Wrapped(const string& text, float x, float y, float w, float px, ImVec4 color, ImFont* font, int maxLines) {
        const std::vector<string> lines = WrapLines(text, w, px, font);
        const float step = LineStep(px);
        const int shown = std::min(maxLines, (int)lines.size());
        for (int i = 0; i < shown; i++) {
            const bool cut = i == shown - 1 && shown < (int)lines.size();
            Label(cut ? lines[i] + " " + lines[i + 1] : lines[i], x, y + step * (i + 0.5f), px, color, font, cut ? w : 0.0f);
        }
        return step * shown;
    }

    float WrappedHeight(const string& text, float w, float px, ImFont* font) {
        return LineStep(px) * WrapLines(text, w, px, font).size();
    }

    float Tag(const string& text, float x, float y, float w, float h) {
        if (w <= 0.0f)
            w = LabelWidth(text, 7.5f, Font::Bold) + 16.0f;
        Box(x, y, w, h, Mint, 4.0f);
        Label(text, x + 8.0f, y + h * 0.5f, 7.5f, Teal, Font::Bold, w - 14.0f);
        return w;
    }

    bool Button(const char* label, float x, float y, float w, float h, UI::ButtonKind kind, bool arrow, bool enabled) {
        ImGui::SetCursorScreenPos(At(x, y));
        return UI::FlatButton(label, ImVec2(w * g_Page.sx, h * g_Page.sy), kind, arrow, enabled, 12.5f);
    }

    void ScrollWhileDragging() {
        const float mouseY = ImGui::GetIO().MousePos.y;
        const float top = ImGui::GetWindowPos().y, edge = UI::S(30.0f);
        const float step = UI::S(400.0f) * ImGui::GetIO().DeltaTime;
        if (mouseY < top + edge)
            ImGui::SetScrollY(std::max(0.0f, ImGui::GetScrollY() - step));
        else if (mouseY > top + ImGui::GetWindowHeight() - edge)
            ImGui::SetScrollY(std::min(ImGui::GetScrollMaxY(), ImGui::GetScrollY() + step));
    }

    bool Link(const char* label, float right, float y, bool arrow) {
        const float px = 12.0f;
        const ImVec2 size = UI::MeasureText(label, Font::Medium, px);
        const float extra = arrow ? UI::S(16.0f) : 0.0f;
        const ImVec2 p = At(right, y);
        const ImVec2 start(p.x - size.x - extra, p.y - size.y * 0.5f);
        ImGui::SetCursorScreenPos(start);
        const bool clicked = ImGui::InvisibleButton(label, ImVec2(size.x + extra, size.y));
        UI::HandCursorIfHovered();
        const ImVec4 color = ImGui::IsItemHovered() ? Ink : Teal;
        UI::DrawLabel(start, label, px, Font::Medium, color);
        if (arrow)
            UI::DrawArrowRight(ImGui::GetWindowDrawList(), ImVec2(p.x - UI::S(5.0f), p.y), UI::S(8.0f), Col(color));
        return clicked;
    }

    bool PageHeader(const char* title, const string& text, bool importButton) {
        Label(title, 31, 102, 23.0f, Ink, Font::Bold);
        Label(text, 31, 130, 11.0f, Gray);
        return importButton && Button("\xE2\x86\x93 Import course", 794, 88, 134, 33, UI::ButtonKind::Outline);
    }

    // ---- Lessons ---------------------------------------------------------------

    bool CourseCard(const TCourse& course, float x, float y) {
        const float w = 287.0f;
        const int percent = CoursePercent(course);
        const bool finished = IsCourseFinished(course);
        const bool started = IsCourseStarted(course);

        // Picture chosen from the id, so a course always keeps the same one.
        int look = 0;
        for (char c : course.id)
            look += (unsigned char)c;

        Box(x, y, w, 238.0f, White, 8.0f, true);
        const PlotKind plot = (PlotKind)(look % 3);
        PlotThumbnail(ImVec2(x * g_Page.sx, y * g_Page.sy), ImVec2(w * g_Page.sx, 86.0f * g_Page.sy), plot,
            plot == PlotKind::Line ? PlotTint::Yellow : PlotTint::Green, UI::S(8.0f), ImDrawFlags_RoundCornersTop);

        const string subject = course.category.empty() ? "General" : course.category;
        const float tagW = std::clamp(LabelWidth(subject, 7.5f, Font::Bold) + 16.0f, 69.0f, 130.0f);
        Tag(subject, x + 13.0f, y + 98.0f, tagW);
        Label(Count((int)course.modules.size(), "module", "modules") + Dot + Count(DeckCount(course), "deck", "decks"),
            x + 13.0f + tagW + 13.0f, y + 108.0f, 8.0f, Gray);

        Label(course.title, x + 13.0f, y + 138.0f, 14.0f, Ink, Font::Medium, w - 26.0f);
        Lesson next;
        const string text = finished ? "You finished every deck."
            : started && NextDeck(course, next) ? "Up next: " + next.deck->name
            : course.description;
        Label(text, x + 13.0f, y + 162.0f, 9.0f, Gray, nullptr, w - 26.0f);
        ProgressBar(x + 13.0f, y + 182.0f, w - 26.0f, (float)percent);

        const string button = finished ? "Review course"
            : started ? string("Continue") + Dot + std::to_string(percent) + "%" : "Start course";
        ImGui::PushID(course.id.c_str());
        const bool clicked = Button(button.c_str(), x + 13.0f, y + 196.0f, w - 26.0f, 33.0f,
            finished ? UI::ButtonKind::Soft : UI::ButtonKind::Primary);
        ImGui::PopID();
        return clicked;
    }

    string DeckPlace(const Lesson& lesson) {
        const string& course = lesson.course->title;
        for (const TModule& module : lesson.course->modules)
            for (const TDeck& deck : module.decks)
                if (&deck == lesson.deck && !module.title.empty() && module.title != course)
                    return course + "  /  " + module.title;
        return course;
    }

    string LessonSubject(const Lesson& lesson) {
        return lesson.course->category.empty() ? "General" : lesson.course->category;
    }

    // Always the same drawing for the same lesson, and different ones side by side.
    PlotKind LessonPlot(const Lesson& lesson) {
        int index = 0;
        for (const TModule& module : lesson.course->modules)
            for (const TDeck& deck : module.decks) {
                if (&deck == lesson.deck)
                    return (PlotKind)(index % 3);
                index++;
            }
        return PlotKind::Arch;
    }

    void RecentlyCompleted(float y) {
        const std::vector<const LessonProgress*> done = CompletedLessons();
        const size_t shown = std::min<size_t>(3, done.size());

        string text = "Recently completed:  ";
        float x = 31.0f;
        for (size_t i = 0; i < shown; i++) {
            text += Fit(done[i]->title, 9.0f, Font::Regular, 180.0f);
            if (done[i]->score >= 0)
                text += Dot + std::to_string(done[i]->score) + "%";
            Label(text, x, y, 9.0f, Gray);
            x += LabelWidth(text, 9.0f) + 14.0f;
            if (i + 1 < shown)
                Box(x, y - 5.0f, 1.0f, 10.0f, Gray, 0.0f);
            x += 15.0f;
            text.clear();
        }
    }

    void MotionPlot(float x, float y, float w, float h, float t, bool arrows) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 a = At(x, y);
        const ImVec2 b = At(x + w, y + h);
        const ImVec2 size(b.x - a.x, b.y - a.y);

        const ImU32 grid = Col(UI::WithAlpha(Teal, 0.22f));
        for (int i = 1; i <= 5; i++) {
            const float lineX = a.x + size.x * i / 5.2f;
            const float lineY = b.y - size.y * (i - 0.6f) / 5.0f;
            dl->AddLine(ImVec2(lineX, a.y), ImVec2(lineX, b.y), grid, 1.0f);
            dl->AddLine(ImVec2(a.x, lineY), ImVec2(b.x, lineY), grid, 1.0f);
        }
        dl->AddLine(a, ImVec2(a.x, b.y), Col(Ink), UI::S(1.6f));
        dl->AddLine(ImVec2(a.x, b.y), b, Col(Ink), UI::S(1.6f));

        auto point = [&](float s) {
            const float height = 1.0f - 4.0f * (s - 0.5f) * (s - 0.5f);
            return ImVec2(a.x + size.x * (0.04f + 0.92f * s), b.y - size.y * (0.06f + 0.88f * height));
        };
        // Dashes of equal length: the curve is drawn in small pieces, every other stretch.
        const float dash = UI::S(6.0f);
        const int pieces = 400;
        float length = 0.0f;
        for (int i = 0; i < pieces; i++) {
            const ImVec2 from = point((float)i / pieces), to = point((i + 1.0f) / pieces);
            if ((int)(length / dash) % 2 == 0)
                dl->AddLine(from, to, Col(Teal), UI::S(3.0f));
            length += std::hypot(to.x - from.x, to.y - from.y);
        }

        const ImVec2 ball = point(t);
        if (arrows) {
            const float head = UI::S(8.0f);
            const float stroke = UI::S(3.0f);
            const ImVec2 right(ball.x + UI::S(60.0f), ball.y);
            dl->AddLine(ball, right, Col(Teal), stroke);
            dl->AddLine(ImVec2(right.x - head, right.y - head), right, Col(Teal), stroke);
            dl->AddLine(ImVec2(right.x - head, right.y + head), right, Col(Teal), stroke);

            const ImVec2 down(ball.x, ball.y + UI::S(112.0f));
            dl->AddLine(ImVec2(ball.x, ball.y + UI::S(20.0f)), down, Col(Ink), stroke);
            dl->AddTriangleFilled(ImVec2(down.x - head * 0.7f, down.y - head), ImVec2(down.x, down.y + head),
                ImVec2(down.x + head * 0.7f, down.y - head), Col(Ink));
        }
        dl->AddCircleFilled(ball, UI::S(11.0f), Col(Amber));
    }

    string PercentText(int percent) {
        return percent < 0 ? "\xE2\x80\x93" : std::to_string(percent) + "%";
    }

    string Count(int n, const char* one, const char* many) {
        return std::to_string(n) + " " + (n == 1 ? one : many);
    }

    string DayLabel(const string& date) {
        const string day = date.substr(0, 10);
        if (day == DayString(0))  return "Today";
        if (day == DayString(-1)) return "Yesterday";
        if (day.size() < 10)      return "";
        static const char* const months[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                              "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
        const int month = std::clamp(std::atoi(day.substr(5, 2).c_str()), 1, 12);
        return string(months[month - 1]) + " " + std::to_string(std::atoi(day.substr(8, 2).c_str()));
    }
}
