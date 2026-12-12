/* StudyModeScreen.cpp
 *
 * The student's home: the lesson to continue, the streak, and what is next.
 */
#include "StudyModeScreen.h"
#include "../../actions/DeckActions.h"
#include "../../components/student/StudentWidgets.h"

#include <functional>
#include <vector>

using std::string;
using std::vector;
using namespace Student;
using UI::ButtonKind;

namespace {
    ImU32 U32(ImVec4 c) { return ImGui::ColorConvertFloat4ToU32(c); }

    // The big dark card: the lesson studied last, or how to get one. Returns
    // what to do if its button was pressed.
    std::function<void()> ContinueCard(const vector<Lesson>& started, bool anyLessons) {
        const ImVec4 soft = UI::WithAlpha(White, 0.82f);
        Box(31, 162, 597, 193, Ink, 10);

        if (!started.empty()) {
            const Lesson& lesson = started.front();
            const vector<TCard>& cards = lesson.deck->cards;
            const int index = ResumeCard(lesson);
            const int percent = LessonPercent(lesson);

            Label("CONTINUE LEARNING", 51, 188, 8.0f, soft, Font::Medium);
            Label(lesson.deck->name, 51, 228, 24.0f, White, Font::Bold, 552);
            if (!cards.empty())
                Label("Card " + std::to_string(index + 1) + " of " + std::to_string(cards.size()) + Dot + cards[index].title,
                    51, 259, 11.0f, soft, nullptr, 552);
            ProgressBar(51, 286, 552, (float)percent, Track);
            Label(std::to_string(percent) + "% complete", 497, 325, 9.0f, soft);
            if (Button("Resume learning", 51, 308, 174, 33, ButtonKind::Accent, true)) {
                const string course = lesson.course->id, deck = lesson.deck->id;
                return [course, deck]() { ResumeLessonAction(course, deck); };
            }
            return nullptr;
        }

        Label("GET STARTED", 51, 188, 8.0f, soft, Font::Medium);
        Label(anyLessons ? "Pick a lesson to start" : "Import your first lesson", 51, 228, 24.0f, White, Font::Bold, 552);
        Label(anyLessons ? "Choose one below, or browse everything you have."
                         : "Open a .fractal file someone shared with you.", 51, 259, 11.0f, soft, nullptr, 552);
        if (Button(anyLessons ? "Browse lessons" : "Import a deck", 51, 308, 174, 33, ButtonKind::Accent, true)) {
            if (anyLessons)
                return []() { SearchLessonsAction(""); };
            return []() { ImportDeckAction(); };
        }
        return nullptr;
    }

    // The last seven days, today on the right.
    void StreakCard() {
        const int streak = StreakDays();
        const bool today = SecondsStudiedOn(DayString(0)) >= 1.0;

        Box(647, 162, 281, 193, Mint, 10);
        Label(streak == 0 ? "Start your streak" : std::to_string(streak) + (streak == 1 ? " day of curiosity" : " days of curiosity"),
            667, 198, 18.0f, Ink, Font::Bold, 245);
        Label(streak == 0 ? "A few minutes a day is enough." : "You\xE2\x80\x99re building a brilliant habit.", 667, 233, 10.0f, Gray);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float size = UI::S(26.0f);
        for (int i = 0; i < 7; i++) {
            const ImVec2 a = At(667.0f + 34.6f * i, 264.0f);
            const ImVec2 center(a.x + size * 0.5f, a.y + size * 0.5f);
            const bool studied = SecondsStudiedOn(DayString(i - 6)) >= 1.0;
            dl->AddRectFilled(a, ImVec2(a.x + size, a.y + size),
                U32(studied ? Teal : ImVec4(0.78f, 0.88f, 0.83f, 1.0f)), UI::S(6.0f));
            if (studied)
                UI::DrawCheck(dl, center, UI::S(8.0f), U32(White));
            else
                dl->AddCircleFilled(center, UI::S(1.2f), U32(Ink));
        }
        Label(today ? "You studied today. Come back tomorrow!"
            : streak == 0 ? "One lesson today gets it going." : "One lesson today keeps your streak alive.", 667, 325, 9.0f, Teal);
    }

    void Stats() {
        const string values[3] = { std::to_string(CompletedLessons().size()), PercentText(AverageScore()),
                                   PercentText(OverallPercent()) };
        const char* const labels[3] = { "Lessons completed", "Average score", "Overall progress" };
        for (int i = 0; i < 3; i++) {
            const float x = 31.0f + 305.0f * i;
            Box(x, 375, 287, 78, White, 8, true);
            Label(values[i], x + 16, 401, 21.0f, Ink, Font::Bold);
            Label(labels[i], x + 16, 430, 10.0f, Gray);
        }
    }

    // Other started lessons first, then new ones. Finished ones are in Explore.
    vector<Lesson> NextLessons(const vector<Lesson>& lessons, const vector<Lesson>& started) {
        vector<Lesson> out(started.begin() + (started.empty() ? 0 : 1), started.end());
        for (const Lesson& lesson : lessons)
            if (!IsLessonStarted(lesson) && !IsLessonCompleted(lesson))
                out.push_back(lesson);
        if (out.size() > 3)
            out.resize(3);
        return out;
    }
}

void StudyModeScreen(GLFWwindow* window) {
    BeginStudentPage("StudyMode", window, SidebarItem::StudyMode);

    std::function<void()> action;      // run at the end, because it can change the lists
    if (PageHeader("Ready for your next discovery?",
            "Welcome back, " + FirstName() + ". A little learning goes a long way.", true))
        action = []() { ImportDeckAction(); };

    const vector<Lesson> lessons = AllLessons();
    const vector<Lesson> started = LessonsInProgress();
    if (auto chosen = ContinueCard(started, !lessons.empty()))
        action = chosen;
    StreakCard();
    Stats();

    Label("Keep exploring", 31, 486, 14.5f, Ink, Font::Medium);
    if (Link("Browse all lessons", 928, 487, true))
        action = []() { SearchLessonsAction(""); };

    const vector<Lesson> next = NextLessons(lessons, started);
    if (next.empty())
        Label(lessons.empty() ? "Lessons you import show up here." : "Nothing new to start. Import a deck to keep going.",
            31, 525, 11.0f, Gray);
    for (int i = 0; i < (int)next.size(); i++) {
        if (LessonCard(next[i], 31.0f + 305.0f * i, 513.0f)) {
            const string course = next[i].course->id, deck = next[i].deck->id;
            action = [course, deck]() { OpenLessonAction(course, deck); };
        }
    }
    RecentlyCompleted(770);

    if (action)
        action();
    EndStudentPage();
}
