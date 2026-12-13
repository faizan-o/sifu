/* LessonScreen.cpp
 *
 * One lesson from start to finish: the introduction, the cards (LessonPlayer)
 * and the result. Also measures the time spent on the cards.
 */
#include "LessonScreen.h"
#include "LessonPlayer.h"
#include "../../components/shared/constants/MyDecksConstants.h"
#include "../../../router/router.h"
#include "../../actions/DeckActions.h"
#include "../../components/student/StudentWidgets.h"
#include "../../dialogs/Dialog.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <vector>

using std::string;
using std::vector;
using namespace Student;
using UI::ButtonKind;

namespace {
    enum class View { Intro, Cards, Complete };

    // The open lesson, kept as ids because an import reloads the courses.
    string g_CourseId;
    string g_DeckId;
    View g_View = View::Intro;
    Screen g_ReturnTo = Screen::SCR_STUDY_MODE;

    // A preview shows this course instead: one module with the designer's deck.
    bool g_Preview = false;
    TCourse g_PreviewCourse;

    bool CurrentLesson(Lesson& lesson) {
        if (!g_Preview)
            return FindLesson(g_CourseId, g_DeckId, lesson);
        lesson = { &g_PreviewCourse, &g_PreviewCourse.modules[0].decks[0] };
        return true;
    }

    // ---- Study time -----------------------------------------------------------

    const double IdleAfter = 120.0;     // seconds without input until the clock stops
    const double CountEvery = 5.0;
    double g_LastInput = 0.0;
    double g_NotCounted = 0.0;

    void CountTime(const Lesson& lesson) {
        if (g_NotCounted <= 0.0)
            return;
        AddStudyTime(lesson, g_NotCounted);
        g_NotCounted = 0.0;
    }

    void MeasureTime(const Lesson& lesson) {
        const ImGuiIO& io = ImGui::GetIO();
        const double now = ImGui::GetTime();
        if (io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f || io.MouseWheel != 0.0f ||
            ImGui::IsAnyMouseDown() || io.InputQueueCharacters.Size > 0)
            g_LastInput = now;

        if (now - g_LastInput < IdleAfter)
            g_NotCounted += std::min(io.DeltaTime, 1.0f);      // a frozen window is not studying
        if (g_NotCounted >= CountEvery)
            CountTime(lesson);
    }

    // ---- Moving around ----------------------------------------------------------

    void Open(const string& courseId, const string& deckId, View view) {
        g_CourseId = courseId;
        g_DeckId = deckId;
        g_View = view;
        g_Preview = false;
        if (CurrentRoute() != Screen::SCR_LESSON)
            g_ReturnTo = CurrentRoute();
    }

    void Save() {
        string error;
        if (!SaveProgress(error))
            ShowNotice("Your progress was not saved", error);
    }

    void StartCards(const Lesson& lesson, int index) {
        if (lesson.deck->cards.empty())
            return;
        if (!IsLessonCompleted(lesson))
            StartLesson(lesson);
        g_View = View::Cards;
        g_LastInput = ImGui::GetTime();
        g_NotCounted = 0.0;
        OpenPlayer(lesson, index);
        Save();
    }

    void AskToStartOver() {
        ShowConfirm("Start from the beginning?",
            "Your answers and finished cards in this deck are cleared. Your last final score is kept.",
            "Start over", []() {
                Lesson lesson;
                if (!FindLesson(g_CourseId, g_DeckId, lesson))
                    return;
                RestartLesson(lesson);
                StartCards(lesson, 0);
            });
    }

    // ---- Drawing -----------------------------------------------------------------

    string Upper(string s) {
        for (char& c : s)
            c = (char)std::toupper((unsigned char)c);
        return s;
    }

    // True when "Save & exit" was pressed.
    bool Header(const Lesson& lesson) {
        Box(0, 0, 1100, 64, White, 0);
        Label(Constants::LogoText, 31, 32, 17.5f, Ink, Font::Bold);
        LabelCentered(lesson.deck->name, 550, 26.5f, 14.5f, Ink, Font::Medium, 560);
        LabelCentered(Upper(DeckPlace(lesson)) + (g_Preview ? "  /  PREVIEW" : ""), 550, 46, 7.2f, Gray, nullptr, 560);
        return Button(g_Preview ? "Exit preview" : "Save & exit", 954, 18.5f, 111, 30, ButtonKind::Neutral);
    }

    // Up to three things to expect: the ideas the lesson explains.
    vector<string> LearningPoints(const TDeck& deck) {
        vector<string> points;
        for (int pass = 0; pass < 2 && points.empty(); pass++)
            for (const TCard& card : deck.cards)
                if ((card.type == CardType::Explanation || pass == 1) && !card.title.empty() && points.size() < 3)
                    points.push_back(card.title);
        return points;
    }

    void Intro(const Lesson& lesson) {
        // The course path does not open locked decks. This covers every other way in.
        if (!IsDeckUnlocked(lesson)) {
            OpenCoursePathAction(lesson.course->id);
            return;
        }

        const TDeck& deck = *lesson.deck;
        const int percent = LessonPercent(lesson);
        const bool completed = IsLessonCompleted(lesson);
        const bool started = IsLessonStarted(lesson);

        // Physics 101 / Mechanics / Forces in Motion. The course is a link to its path.
        const string first = UI::FitLabel(lesson.course->title, Font::Regular, 10.9f, 300.0f * CurrentPage().sx);
        const float firstW = LabelWidth(first, 9.0f);
        Label(first, 99.0f, 103, 9.0f, Gray);
        Label(DeckPlace(lesson).substr(lesson.course->title.size()) + "  /  " + deck.name, 99.0f + firstW, 103, 9.0f, Gray, nullptr, 590);
        ImGui::SetCursorScreenPos(At(99.0f, 95));
        const bool coursePath = ImGui::InvisibleButton("##course", ImVec2(firstW * CurrentPage().sx, 16.0f * CurrentPage().sy));
        UI::HandCursorIfHovered();

        Box(99.0f, 139, 900, 508, White, 12, true);

        // Left: what the lesson is about
        const float x = 127.5f;
        Tag(Upper(LessonSubject(lesson) + (lesson.course->level.empty() ? "" : Dot + lesson.course->level)), x, 163);
        float y = 207.0f;
        y += Wrapped(deck.name, x, y, 440, 37.0f, Ink, Font::Bold, 2) + 14.0f;
        y += Wrapped(deck.description.empty() ? lesson.course->description : deck.description, x, y, 440, 12.0f, Gray, nullptr, 3) + 30.0f;

        int activities = 0;
        for (const TCard& card : deck.cards)
            activities += card.type != CardType::Explanation;
        const string gap = "    \xC2\xB7    ";
        Label(Count((int)deck.cards.size(), "card", "cards") + gap + Count(LessonMinutes(deck), "minute", "minutes") + gap +
            Count(activities, "activity", "activities"), x, y, 9.5f, Ink, Font::Medium);
        y += 46.0f;

        const vector<string> points = LearningPoints(deck);
        if (!points.empty())
            Label("WHAT YOU\xE2\x80\x99LL LEARN", x, y, 8.0f, Teal, Font::Bold);
        for (const string& point : points) {
            y += 28.0f;
            const ImVec2 p = At(x + 5.0f, y);
            UI::DrawCheck(ImGui::GetWindowDrawList(), p, UI::S(8.0f), ImGui::ColorConvertFloat4ToU32(Ink));
            Label(point, x + 17.0f, y, 11.0f, Ink, nullptr, 420);
        }

        // Right: illustration and progress
        Box(595.5f, 139, 404, 319, Mint, 10, false, ImDrawFlags_RoundCornersTopRight);
        MotionPlot(629, 170, 342, 248, 0.5f, true);

        Box(595.5f, 477, 377, 77, Mint, 8);
        Label(completed ? "You finished this deck. Well done!"
            : percent > 0 ? "Welcome back! You\xE2\x80\x99re " + std::to_string(percent) + "% of the way there."
            : started ? "Welcome back! Pick up where you left off." : "Ready when you are.", 613, 500, 10.0f, Ink, Font::Bold);
        ProgressBar(613, 525, 342, (float)percent);

        // Buttons
        bool open = false, restart = false;
        const bool hasCards = !deck.cards.empty();
        if (completed || started) {
            open = Button(completed ? "Review deck" : "Resume deck", x, 590, 191, 33, ButtonKind::Primary, true, hasCards);
            restart = Button("Start from the beginning", 333, 590, 195, 33, ButtonKind::Neutral, false, hasCards);
        }
        else {
            open = Button("Start deck", x, 590, 191, 33, ButtonKind::Primary, true, hasCards);
            if (!hasCards)
                Label("This deck has no cards yet.", 333, 606, 11.0f, Gray);
        }

        LabelCentered("Learn at your own pace. Your progress is saved automatically.", 550, 693, 9.5f, Gray);

        if (open)
            StartCards(lesson, completed ? 0 : ResumeCard(lesson));
        else if (restart)
            AskToStartOver();
        else if (coursePath)
            OpenCoursePathAction(lesson.course->id);
    }

    string Duration(double seconds) {
        const int total = (int)seconds;
        if (total >= 3600)
            return std::to_string(total / 3600) + "h " + std::to_string(total % 3600 / 60) + "m";
        if (total >= 60)
            return std::to_string(total / 60) + "m " + std::to_string(total % 60) + "s";
        return std::to_string(total) + "s";
    }

    void Star(float x, float y, float radius) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 center = At(x, y);
        const float r = UI::S(radius);
        ImVec2 points[10];
        for (int i = 0; i < 10; i++) {
            const float angle = -1.5707963f + 0.6283185f * i;
            const float length = i % 2 == 0 ? r : r * 0.42f;
            points[i] = ImVec2(center.x + cosf(angle) * length, center.y + sinf(angle) * length);
        }
        dl->AddConcavePolyFilled(points, 10, ImGui::ColorConvertFloat4ToU32(Amber));
    }

    void Complete(const Lesson& lesson) {
        const LessonProgress* p = FindProgress(lesson);
        if (!p) {
            g_View = View::Intro;
            return;
        }
        const int cards = (int)lesson.deck->cards.size();

        Box(183.5f, 102.5f, 733, 592, White, 12, true);
        ImGui::GetWindowDrawList()->AddCircleFilled(At(550, 184.5f), UI::S(56.0f), ImGui::ColorConvertFloat4ToU32(Cream));
        Star(550, 184.5f, 24.0f);

        const string tag = "DECK COMPLETE";
        const float tagW = LabelWidth(tag, 7.5f, Font::Bold) + 16.0f;
        Tag(tag, 550 - tagW * 0.5f, 257, tagW);
        LabelCentered("You\xE2\x80\x99ve got momentum, " + FirstName() + "!", 550, 319, 30.0f, Ink, Font::Bold, 680);
        Lesson next;
        const bool more = NextDeck(*lesson.course, next);
        LabelCentered(more ? "Up next: " + next.deck->name : "You finished every deck of " + lesson.course->title + ".",
            550, 357, 12.0f, Gray, nullptr, 680);

        const int wrong = (int)p->wrong.size();
        const string values[4] = { PercentText(p->score), std::to_string(p->correct.size()), std::to_string(wrong), Duration(p->seconds) };
        const char* const labels[4] = { "Final score", "Correct answers", wrong == 1 ? "Incorrect answer" : "Incorrect answers", "Time spent" };
        for (int i = 0; i < 4; i++) {
            const float x = 210.5f + 172.0f * i;
            Box(x, 398, 163, 87, i == 0 ? Mint : Warm, 8);
            Label(values[i], x + 17, 428, 23.0f, Ink, Font::Bold);
            Label(labels[i], x + 17, 460, 9.0f, Gray);
        }

        Label(lesson.deck->name, 210.5f, 522, 13.0f, Ink, Font::Medium, 420);
        LabelRight(std::to_string(cards) + " of " + Count(cards, "card", "cards") + Dot + "100% completed", 889.0f, 522, 9.0f, Teal);
        ProgressBar(210.5f, 544, 679, 100.0f);

        const bool review = Button("Review deck", 353, 585, 166, 34, ButtonKind::Neutral);
        const bool onwards = Button(more ? "Continue course" : "Back to course", 533, 585, 214, 34, ButtonKind::Primary, true);

        const string saved = "Your progress has been saved.";
        const float savedW = LabelWidth(saved, 9.0f);
        UI::DrawCheck(ImGui::GetWindowDrawList(), At(550 - savedW * 0.5f - 6.0f, 652), UI::S(7.0f), ImGui::ColorConvertFloat4ToU32(Teal));
        Label(saved, 550 - savedW * 0.5f + 5.0f, 652, 9.0f, Teal);

        if (review)
            StartCards(lesson, 0);
        else if (onwards)
            OpenCoursePathAction(lesson.course->id);
    }
}

void ShowLessonIntro(const string& courseId, const string& deckId) { Open(courseId, deckId, View::Intro); }

void ShowLessonCards(const string& courseId, const string& deckId) {
    Open(courseId, deckId, View::Intro);
    Lesson lesson;
    if (FindLesson(courseId, deckId, lesson))
        StartCards(lesson, IsLessonCompleted(lesson) ? 0 : ResumeCard(lesson));
}

void ShowLessonPreview(const TDeck& deck, const vector<TAsset>& images, int index) {
    if (deck.cards.empty())
        return;
    Open("", "", View::Cards);
    g_Preview = true;
    g_PreviewCourse = TCourse();
    g_PreviewCourse.title = deck.name;
    g_PreviewCourse.category = deck.category;
    g_PreviewCourse.level = deck.level;
    g_PreviewCourse.modules.emplace_back();
    g_PreviewCourse.modules[0].decks.push_back(deck);

    g_PreviewCourse.assets = images;

    Lesson lesson;
    CurrentLesson(lesson);
    OpenPlayer(lesson, index, true);
}

void LessonScreen(GLFWwindow* window) {
    Lesson lesson;
    if (!CurrentLesson(lesson)) {
        GoToRoute(Screen::SCR_STUDY_MODE);
        BeginLessonPage("Lesson", window, Warm);
        EndStudentPage();
        return;
    }

    const bool studying = g_View == View::Cards;
    BeginLessonPage("Lesson", window, studying ? PlayerBackground(lesson) : Warm);
    const bool exit = Header(lesson);

    bool finished = false;      // a preview has no result page

    switch (g_View) {
    case View::Intro:    Intro(lesson); break;
    case View::Complete: Complete(lesson); break;
    case View::Cards:
        if (g_Preview) {
            finished = LessonPlayer(lesson) == PlayerEvent::Finished;
            break;
        }
        MeasureTime(lesson);
        switch (LessonPlayer(lesson)) {
        case PlayerEvent::None:
            break;
        case PlayerEvent::CardChanged:
            CountTime(lesson);
            Save();
            break;
        case PlayerEvent::Finished:
            CountTime(lesson);
            Save();
            g_View = View::Complete;
            break;
        }
        break;
    }

    if (g_Preview) {
        if (exit || finished)
            GoToRoute(g_ReturnTo);
    }
    else if (exit) {
        if (studying)
            CountTime(lesson);
        Save();
        GoToRoute(g_ReturnTo);
    }
    EndStudentPage();
}
