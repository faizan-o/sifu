/* ProgressScreen.cpp
 *
 * Everything in progress.fractal as numbers: totals, minutes per day, the
 * strongest subjects and every lesson studied.
 */
#include "ProgressScreen.h"
#include "../../actions/DeckActions.h"
#include "../../components/student/StudentWidgets.h"

#include <algorithm>
#include <map>
#include <vector>

using std::string;
using std::vector;
using namespace Student;

namespace {
    const char* const Periods[] = { "This week", "This month", "All time" };
    int g_Period = 1;

    // First day of the chosen period. Dates sort as text.
    string PeriodStart() {
        if (g_Period == 0) return DayString(-DayOfWeek());
        if (g_Period == 1) return DayString(0).substr(0, 8) + "01";
        return "";
    }

    void Stats() {
        const string from = PeriodStart();
        int completed = 0, started = 0;
        for (const LessonProgress& p : AllProgress()) {
            started += p.started >= from;
            completed += !p.completed.empty() && p.completed >= from;
        }

        // Overall completion is about everything imported, whatever the period.
        const string values[4] = { std::to_string(completed), std::to_string(started),
                                   PercentText(AverageScore(from)), PercentText(OverallPercent()) };
        const char* const labels[4] = { "Lessons completed", "Lessons started", "Average score", "Overall completion" };
        for (int i = 0; i < 4; i++) {
            const float x = 31.0f + 229.0f * i;
            Box(x, 166, 210, 92, White, 8, true);
            Label(values[i], x + 16, 197, 23.0f, Ink, Font::Bold);
            Label(labels[i], x + 16, 231, 10.0f, Gray);
        }
    }

    // Minutes studied on each day of this week. The best day is amber.
    void Activity() {
        const char* const names[7] = { "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun" };
        Box(31, 278, 557, 196, White, 8, true);
        Label("Learning activity", 49, 303, 13.5f, Ink, Font::Medium);
        Label(string("Minutes studied") + Dot + "This week", 49, 324, 9.0f, Gray);

        double minutes[7] = {};
        double best = 0.0;
        for (int i = 0; i <= DayOfWeek(); i++) {
            minutes[i] = SecondsStudiedOn(DayString(i - DayOfWeek())) / 60.0;
            best = std::max(best, minutes[i]);
        }

        for (int i = 0; i < 7; i++) {
            const float x = 63.0f + 74.0f * i;
            const float w = 37.5f;
            const bool studied = minutes[i] > 0.0;
            const float h = studied ? std::max(3.0f, (float)(minutes[i] / best) * 72.0f) : 2.0f;
            Box(x, 431.5f - h, w, h, !studied ? Track : minutes[i] == best ? Amber : Teal, studied ? 4.0f : 1.0f);
            LabelCentered(names[i], x + w * 0.5f, 451, 8.0f, Gray);

            ImGui::PushID(i);
            ImGui::SetCursorScreenPos(At(x, 350));
            ImGui::InvisibleButton("##day", ImVec2(w * CurrentPage().sx, 110.0f * CurrentPage().sy));
            if (ImGui::IsItemHovered())
                LabelCentered(Count((int)(minutes[i] + 0.5), "minute", "minutes"), x + w * 0.5f, 422.0f - h, 9.0f, Ink, Font::Medium);
            ImGui::PopID();
        }
    }

    // Average score of each subject, best first.
    void Subjects() {
        Box(608, 278, 320, 196, White, 8, true);
        Label("Your strongest subjects", 625, 303, 13.5f, Ink, Font::Medium);

        struct Total { int sum = 0, count = 0; };
        std::map<string, Total> totals;
        for (const Lesson& lesson : AllLessons()) {
            const LessonProgress* p = FindProgress(lesson);
            const int score = !p ? -1 : p->completed.empty() ? LessonScore(*p) : p->score;
            if (score < 0)
                continue;
            Total& total = totals[LessonSubject(lesson)];
            total.sum += score;
            total.count++;
        }

        vector<std::pair<int, string>> best;
        for (const auto& subject : totals)
            best.push_back({ subject.second.sum / subject.second.count, subject.first });
        std::stable_sort(best.begin(), best.end(), [](const auto& a, const auto& b) { return a.first > b.first; });

        if (best.empty())
            Label("Answer some questions to see your scores.", 625, 342, 10.0f, Gray, nullptr, 285);
        for (int i = 0; i < (int)best.size() && i < 3; i++) {
            const float y = 341.5f + 44.0f * i;
            Label(best[i].second, 625, y, 10.0f, Ink, Font::Medium, 220);
            LabelRight(std::to_string(best[i].first) + "%", 910, y, 10.0f, Teal, Font::Bold);
            ProgressBar(625, y + 14.0f, 285, (float)best[i].first);
        }
    }

    // True when the row's button was pressed.
    bool LessonRow(const Lesson& lesson, float y) {
        const int percent = LessonPercent(lesson);
        Label(lesson.deck->name, 0, y + 24, 10.5f, Ink, Font::Medium, 345);
        ProgressBar(363, y + 22, 120, (float)percent);
        Label(std::to_string(percent) + "%", 496, y + 24, 9.0f, Gray);
        Label(DayLabel(FindProgress(lesson)->lastStudied), 572, y + 24, 10.0f, Gray);

        ImGui::PushID(lesson.course->id.c_str());
        ImGui::PushID(lesson.deck->id.c_str());
        const bool clicked = Button(IsLessonCompleted(lesson) ? "Review" : "Resume", 735, y + 8, 122, 33, UI::ButtonKind::Soft, true);
        ImGui::PopID();
        ImGui::PopID();
        return clicked;
    }

    // Fills in the lesson whose button was pressed.
    void Lessons(string& openCourse, string& openDeck) {
        Box(31, 494, 897, 226, White, 8, true);
        Label("Your lessons", 49, 518, 13.5f, Ink, Font::Medium);
        Label("DECK", 49, 546, 7.5f, Gray, Font::Medium);
        Label("PROGRESS", 412, 546, 7.5f, Gray, Font::Medium);
        Label("LAST STUDIED", 621, 546, 7.5f, Gray, Font::Medium);
        Label("ACTION", 784, 546, 7.5f, Gray, Font::Medium);
        Box(49, 566, 861, 1, Colors::BorderColor, 0);

        vector<Lesson> lessons;
        for (const Lesson& lesson : AllLessons())
            if (FindProgress(lesson))
                lessons.push_back(lesson);
        std::stable_sort(lessons.begin(), lessons.end(), [](const Lesson& a, const Lesson& b) {
            return FindProgress(a)->lastStudied > FindProgress(b)->lastStudied; });

        if (lessons.empty()) {
            Label("Lessons you start are listed here.", 49, 596, 11.5f, Gray);
            return;
        }

        // Scrolls when there are more than three. Positions inside start at its top left.
        const float step = 49.0f;
        ImGui::SetCursorScreenPos(At(49, 568));
        ImGui::BeginChild("##lessons", ImVec2(873.0f * CurrentPage().sx, 149.0f * CurrentPage().sy));
        for (int i = 0; i < (int)lessons.size(); i++) {
            if (LessonRow(lessons[i], step * i)) {
                openCourse = lessons[i].course->id;
                openDeck = lessons[i].deck->id;
            }
            if (i + 1 < (int)lessons.size())
                Box(0, step * (i + 1), 861, 1, Colors::BorderColor, 0);
        }
        ImGui::SetCursorPos(ImVec2(0.0f, 0.0f));
        ImGui::Dummy(ImVec2(1.0f, (step * lessons.size() - 4.0f) * CurrentPage().sy));
        ImGui::EndChild();
    }
}

void ProgressScreen(GLFWwindow* window) {
    BeginStudentPage("Progress", window, SidebarItem::Progress);

    PageHeader("Look how far you\xE2\x80\x99ve come.",
        "Every lesson is a step forward. Here\xE2\x80\x99s your learning story.", false);
    ImGui::SetCursorScreenPos(At(789, 88));
    UI::Dropdown("##period", g_Period, Periods, 3, 139.0f * CurrentPage().sx);

    Stats();
    Activity();
    Subjects();
    string openCourse, openDeck;
    Lessons(openCourse, openDeck);
    RecentlyCompleted(747);

    if (!openDeck.empty())
        ResumeLessonAction(openCourse, openDeck);
    EndStudentPage();
}
