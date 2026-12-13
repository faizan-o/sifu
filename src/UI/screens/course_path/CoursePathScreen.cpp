/* CoursePathScreen.cpp */

#include "CoursePathScreen.h"
#include "../../actions/DeckActions.h"
#include "../../components/student/StudentWidgets.h"
#include "../../dialogs/Dialog.h"
#include "../../../backend/storage/DeckStorage.h"
#include "../../../router/router.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <utility>

using std::string;
using namespace Student;
using UI::ButtonKind;
using UI::S;

namespace {
    const float Pi = 3.14159265f;

    // The path is drawn in its own scrolling area of this size.
    const float PathX = 31.0f, PathY = 162.0f, PathW = 590.0f, PathH = 606.0f;
    const float BannerW = 574.0f, BannerH = 72.0f;
    const float CenterX = BannerW * 0.5f;
    const float Step = 106.0f;                  // from one deck to the next
    const float Radius = 31.0f;
    const float Bend[] = { 0.0f, -62.0f, -92.0f, -62.0f, 0.0f, 62.0f, 92.0f, 62.0f };

    enum class NodeState { Passed, Current, Open, Locked };

    string g_CourseId;
    bool g_ScrollToCurrent = false;

    // What was clicked. Runs after drawing, because it can change the courses.
    std::function<void()> g_Clicked;

    ImU32 U32(ImVec4 c) { return ImGui::ColorConvertFloat4ToU32(c); }
    ImVec4 Darker(ImVec4 c) { return ImVec4(c.x * 0.8f, c.y * 0.8f, c.z * 0.8f, c.w); }

    NodeState StateOf(const Lesson& lesson, const TDeck* next) {
        if (lesson.deck == next)     return NodeState::Current;
        if (IsDeckPassed(lesson))    return NodeState::Passed;
        return IsDeckUnlocked(lesson) ? NodeState::Open : NodeState::Locked;
    }

    int PassedDecks(const TCourse& course, const TModule& module) {
        int passed = 0;
        for (const TDeck& deck : module.decks)
            passed += IsDeckPassed({ &course, &deck });
        return passed;
    }

    bool IsModuleUnlocked(const TCourse& course, const TModule& module) {
        for (const TDeck& deck : module.decks)
            if (IsDeckUnlocked({ &course, &deck }))
                return true;
        return false;
    }

    // ---- Icons -----------------------------------------------------------------

    void LockIcon(ImDrawList* dl, ImVec2 c, float size, ImU32 color) {
        const float w = size * 0.5f;
        dl->AddRectFilled(ImVec2(c.x - w, c.y - size * 0.05f), ImVec2(c.x + w, c.y + size * 0.65f), color, size * 0.14f);
        dl->PathArcTo(ImVec2(c.x, c.y - size * 0.05f), size * 0.32f, Pi, Pi * 2.0f, 16);
        dl->PathStroke(color, 0, size * 0.16f);
    }

    void StarIcon(ImDrawList* dl, ImVec2 c, float radius, ImU32 color) {
        ImVec2 points[10];
        for (int i = 0; i < 10; i++) {
            const float angle = -Pi * 0.5f + Pi * 0.2f * i;
            const float length = i % 2 == 0 ? radius : radius * 0.45f;
            points[i] = ImVec2(c.x + cosf(angle) * length, c.y + sinf(angle) * length);
        }
        dl->AddConcavePolyFilled(points, 10, color);
    }

    // A round button that looks raised.
    void Disc(ImVec2 c, ImVec4 color) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddCircleFilled(ImVec2(c.x, c.y + S(5.0f)), S(Radius), U32(Darker(color)), 48);
        dl->AddCircleFilled(c, S(Radius), U32(color), 48);
    }

    // Dots from one deck to the next.
    void Trail(ImVec2 a, ImVec2 b, bool open) {
        const float length = std::sqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y));
        const float edge = S(Radius + 14.0f);
        for (float at = edge; at <= length - edge; at += S(11.0f)) {
            const float t = at / length;
            ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t),
                S(2.6f), U32(open ? UI::WithAlpha(Teal, 0.55f) : Track));
        }
    }

    // ---- Path --------------------------------------------------------------------

    void ModuleBanner(const TCourse& course, int index, float y) {
        const TModule& module = course.modules[index];
        const bool unlocked = IsModuleUnlocked(course, module);
        const ImVec4 text = unlocked ? White : Gray;

        Box(0, y, BannerW, BannerH, unlocked ? Teal : Track, 10);
        Label("MODULE " + std::to_string(index + 1), 20, y + 18, 8.0f, UI::WithAlpha(text, 0.85f), Font::Bold);
        Label(module.title, 20, y + 37, 15.0f, text, Font::Bold, 440);
        if (!module.description.empty())
            Label(module.description, 20, y + 56, 9.5f, UI::WithAlpha(text, 0.85f), nullptr, 440);

        if (unlocked)
            LabelRight(std::to_string(PassedDecks(course, module)) + " / " + Count((int)module.decks.size(), "deck", "decks"),
                BannerW - 20.0f, y + BannerH * 0.5f, 10.5f, text, Font::Medium);
        else
            LockIcon(ImGui::GetWindowDrawList(), At(BannerW - 32.0f, y + BannerH * 0.5f - 3.0f), S(16.0f), U32(Gray));
    }

    string DeckDetail(const Lesson& lesson, NodeState state) {
        const int cards = (int)lesson.deck->cards.size();
        if (cards == 0)
            return "No cards yet";
        string text = Count(cards, "card", "cards") + Dot + std::to_string(LessonMinutes(*lesson.deck)) + " min";
        const LessonProgress* progress = FindProgress(lesson);
        if (state == NodeState::Passed && progress && progress->score >= 0)
            text += Dot + std::to_string(progress->score) + "%";
        else if (state != NodeState::Passed && LessonPercent(lesson) > 0)
            text += Dot + std::to_string(LessonPercent(lesson)) + "% done";
        return text;
    }

    void DeckNode(const Lesson& lesson, NodeState state, const TDeck* next, float x, float y, bool labelRight) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 c = At(x, y);
        const bool locked = state == NodeState::Locked;
        const float r = S(Radius);

        ImGui::PushID(lesson.deck->id.c_str());
        ImGui::SetCursorScreenPos(ImVec2(c.x - r, c.y - r));
        const bool clicked = ImGui::InvisibleButton("##node", ImVec2(r * 2.0f, r * 2.0f + S(5.0f)));
        const bool held = ImGui::IsItemActive() && !locked;
        UI::HandCursorIfHovered();
        ImGui::PopID();

        // Around the current deck: how much of it is done.
        if (state == NodeState::Current) {
            const float ring = r + S(9.0f);
            dl->AddCircle(ImVec2(c.x, c.y + S(2.5f)), ring, U32(Track), 64, S(5.0f));
            const int percent = LessonPercent(lesson);
            if (percent > 0) {
                dl->PathArcTo(ImVec2(c.x, c.y + S(2.5f)), ring, -Pi * 0.5f, -Pi * 0.5f + Pi * 2.0f * percent / 100.0f, 64);
                dl->PathStroke(U32(Teal), 0, S(5.0f));
            }
        }

        const ImVec4 color = locked ? Track : state == NodeState::Current ? Amber : Teal;
        const ImVec2 face(c.x, c.y + (held ? S(3.0f) : 0.0f));
        Disc(face, color);
        switch (state) {
        case NodeState::Passed:  UI::DrawCheck(dl, face, S(22.0f), U32(White)); break;
        case NodeState::Current: StarIcon(dl, face, S(16.0f), U32(White)); break;
        case NodeState::Open:    UI::DrawPlay(dl, face, S(20.0f), U32(White)); break;
        case NodeState::Locked:  LockIcon(dl, ImVec2(face.x, face.y - S(4.0f)), S(20.0f), U32(Gray)); break;
        }

        // Name beside the deck, on the side with more room.
        const ImVec4 nameColor = locked ? Gray : Ink;
        const string detail = DeckDetail(lesson, state);
        const float gap = Radius + 20.0f;
        if (labelRight) {
            const float width = BannerW - x - gap;
            Label(lesson.deck->name, x + gap, y - 7, 13.0f, nameColor, Font::Bold, width);
            Label(detail, x + gap, y + 11, 9.5f, Gray, nullptr, width);
        }
        else {
            const float right = x - gap;
            // Label's line height is 1.21 of its size.
            const string name = UI::FitLabel(lesson.deck->name, Font::Bold, 13.0f * 1.21f, right * CurrentPage().sx);
            LabelRight(name, right, y - 7, 13.0f, nameColor, Font::Bold);
            LabelRight(detail, right, y + 11, 9.5f, Gray);
        }

        if (state == NodeState::Current) {
            const string text = IsLessonStarted(lesson) ? "CONTINUE" : "START";
            const float w = LabelWidth(text, 8.5f, Font::Bold) + 20.0f;
            const float top = y - Radius - 36.0f;
            Box(x - w * 0.5f, top, w, 21, White, 6, true);
            LabelCentered(text, x, top + 10.5f, 8.5f, Teal, Font::Bold);
        }

        if (!clicked)
            return;
        if (locked) {
            ShowNotice("This deck is locked", next ? "Finish \"" + next->name + "\" first. Decks open one after the other."
                                                   : "Finish the decks before it first.");
            return;
        }
        const string course = lesson.course->id, deck = lesson.deck->id;
        g_Clicked = [course, deck]() { OpenLessonAction(course, deck); };
    }

    // The star at the end of the path.
    void Finish(float y, bool done) {
        Disc(At(CenterX, y), done ? Amber : Track);
        StarIcon(ImGui::GetWindowDrawList(), At(CenterX, y), S(17.0f), U32(done ? White : Gray));
        LabelCentered(done ? "Course complete!" : "Finish every deck to complete the course", CenterX, y + 56, 11.5f,
            done ? Ink : Gray, Font::Medium);
    }

    void Path(const TCourse& course, const TDeck* next) {
        ImGui::SetCursorScreenPos(At(PathX, PathY));
        ImGui::BeginChild("##path", ImVec2(PathW * CurrentPage().sx, PathH * CurrentPage().sy));

        // From here on (0, 0) is the top left of the path.
        float y = 0.0f;
        float currentY = 0.0f;
        for (int m = 0; m < (int)course.modules.size(); m++) {
            const TModule& module = course.modules[m];
            ModuleBanner(course, m, y);
            y += BannerH;
            if (module.decks.empty()) {
                LabelCentered("No decks in this module yet", CenterX, y + 28, 10.5f, Gray);
                y += 56.0f;
                continue;
            }

            y += 84.0f;
            for (int d = 0; d < (int)module.decks.size(); d++) {
                const Lesson lesson = { &course, &module.decks[d] };
                const NodeState state = StateOf(lesson, next);
                const float x = CenterX + Bend[d % 8];
                if (d > 0)
                    Trail(At(CenterX + Bend[(d - 1) % 8], y - Step), At(x, y), state != NodeState::Locked);
                if (state == NodeState::Current)
                    currentY = y;
                DeckNode(lesson, state, next, x, y, Bend[d % 8] <= 0.0f);
                y += Step;
            }
            y -= Step - 68.0f;
        }
        y += 34.0f;
        Finish(y, IsCourseFinished(course));
        y += 80.0f;

        ImGui::SetCursorPos(ImVec2(0.0f, 0.0f));
        ImGui::Dummy(ImVec2(1.0f, y * CurrentPage().sy));
        if (g_ScrollToCurrent) {
            g_ScrollToCurrent = false;
            ImGui::SetScrollY(std::max(0.0f, (currentY - PathH * 0.5f) * CurrentPage().sy));
        }
        ImGui::EndChild();
    }

    // ---- Beside the path ---------------------------------------------------------

    void Overview(const TCourse& course, const TDeck* next) {
        const float x = 640.0f, w = 288.0f, pad = 20.0f;
        const float inner = w - pad * 2.0f;
        const bool started = IsCourseStarted(course);
        int passed = 0;
        for (const TModule& module : course.modules)
            passed += PassedDecks(course, module);

        // What to do next
        Box(x, PathY, w, 218, Ink, 10);
        const ImVec4 soft = UI::WithAlpha(White, 0.82f);
        Label(next ? started ? "UP NEXT" : "START HERE" : started ? "WELL DONE" : "NOTHING HERE YET", x + pad, PathY + 26, 8.0f, soft, Font::Medium);
        Wrapped(next ? next->name : started ? "You finished this course" : "This course has no cards", x + pad, PathY + 40, inner, 19.0f, White, Font::Bold, 2);
        ProgressBar(x + pad, PathY + 112, inner, (float)CoursePercent(course));
        Label(std::to_string(passed) + " of " + Count(DeckCount(course), "deck", "decks") + " finished", x + pad, PathY + 134, 9.5f, soft);
        if (next) {
            const string courseId = course.id, deckId = next->id;
            if (Button(started ? "Continue" : "Start course", x + pad, PathY + 160, inner, 36, ButtonKind::Accent, true))
                g_Clicked = [courseId, deckId]() { OpenLessonAction(courseId, deckId); };
        }
        else if (Button("Find another course", x + pad, PathY + 160, inner, 36, ButtonKind::Accent, true)) {
            g_Clicked = []() { SearchLessonsAction(""); };
        }

        // The modules
        const int shown = std::min<int>((int)course.modules.size(), 8);
        const bool more = shown < (int)course.modules.size();
        const float top = PathY + 236.0f;
        Box(x, top, w, 52.0f + 32.0f * shown + (more ? 26.0f : 0.0f), White, 10, true);
        Label("Modules", x + pad, top + 25, 13.0f, Ink, Font::Medium);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        for (int m = 0; m < shown; m++) {
            const TModule& module = course.modules[m];
            const float y = top + 58.0f + 32.0f * m;
            const int done = PassedDecks(course, module);
            const int total = (int)module.decks.size();
            const bool unlocked = IsModuleUnlocked(course, module);
            const ImVec2 icon = At(x + pad + 6.0f, y);
            if (total > 0 && done == total)  UI::DrawCheck(dl, icon, S(10.0f), U32(Teal));
            else if (unlocked)               dl->AddCircleFilled(icon, S(4.0f), U32(Amber));
            else                             LockIcon(dl, ImVec2(icon.x, icon.y - S(2.0f)), S(10.0f), U32(Gray));
            Label(module.title, x + pad + 22.0f, y, 10.5f, unlocked ? Ink : Gray, nullptr, inner - 70.0f);
            LabelRight(std::to_string(done) + "/" + std::to_string(total), x + w - pad, y, 9.5f, Gray);
        }
        if (more)
            Label("and " + std::to_string((int)course.modules.size() - shown) + " more", x + pad + 22.0f, top + 58.0f + 32.0f * shown, 9.5f, Gray);
    }

    void Header(const TCourse& course) {
        const string back = "< All courses";
        const float px = 9.5f;
        ImGui::SetCursorScreenPos(At(31, 74));
        if (ImGui::InvisibleButton("##back", ImVec2(LabelWidth(back, px) * CurrentPage().sx, 18.0f * CurrentPage().sy)))
            g_Clicked = []() { SearchLessonsAction(""); };
        UI::HandCursorIfHovered();
        Label(back, 31, 83, px, ImGui::IsItemHovered() ? Ink : Gray);

        Label(course.title, 31, 111, 23.0f, Ink, Font::Bold, 890);
        string meta = Count((int)course.modules.size(), "module", "modules") + Dot + Count(DeckCount(course), "deck", "decks") +
            Dot + Count(EstimateMinutes(course), "minute", "minutes");
        if (!course.level.empty())       meta += Dot + course.level;
        if (!course.description.empty()) meta += Dot + course.description;
        Label(meta, 31, 139, 10.5f, Gray, nullptr, 890);
    }
}

void ShowCoursePath(const string& courseId) {
    g_CourseId = courseId;
    g_ScrollToCurrent = true;
}

void CoursePathScreen(GLFWwindow* window) {
    BeginStudentPage("CoursePath", window, SidebarItem::Explore);

    if (const StoredCourse* stored = FindStudyCourse(g_CourseId)) {
        Lesson next;
        NextDeck(stored->course, next);
        Header(stored->course);
        Path(stored->course, next.deck);
        Overview(stored->course, next.deck);
    }
    else {
        g_Clicked = []() { SearchLessonsAction(""); };      // the course is gone
    }

    EndStudentPage();

    if (g_Clicked)
        std::exchange(g_Clicked, nullptr)();
}
