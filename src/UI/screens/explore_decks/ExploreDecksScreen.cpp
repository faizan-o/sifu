/* ExploreDecksScreen.cpp
 *
 * Every lesson (deck) of the courses in decks/study, with search and filters.
 */
#include "ExploreDecksScreen.h"
#include "../../actions/DeckActions.h"
#include "../../components/student/StudentWidgets.h"
#include "../../components/shared/pagination/Pagination.h"

#include <algorithm>
#include <cctype>
#include <vector>

using std::string;
using std::vector;
using namespace Student;

namespace {
    const char* const SortOptions[] = { "Recommended", "A to Z", "Shortest first" };
    const int PageSize = 6;

    // Kept between frames.
    string g_Search;
    string g_Subject;            // "" = all
    string g_Level;              // "" = any
    int g_Sort = 0;
    int g_Page = 1;

    string Lower(string s) {
        for (char& c : s)
            c = (char)std::tolower((unsigned char)c);
        return s;
    }

    // Looks in the lesson, its course and the text of its cards.
    bool MatchesSearch(const Lesson& lesson, const string& needle) {
        if (needle.empty())
            return true;
        const TDeck& deck = *lesson.deck;
        string text = deck.name + "\n" + deck.description + "\n" + lesson.course->title + "\n" + LessonSubject(lesson);
        for (const TCard& card : deck.cards)
            text += "\n" + card.title + "\n" + card.heading + "\n" + card.body + "\n" + card.question;
        return Lower(text).find(needle) != string::npos;
    }

    // Started lessons first, then new ones, finished ones last.
    int Rank(const Lesson& lesson) {
        return IsLessonStarted(lesson) ? 0 : IsLessonCompleted(lesson) ? 2 : 1;
    }

    vector<Lesson> VisibleLessons(const vector<Lesson>& all) {
        const string needle = Lower(g_Search);
        vector<Lesson> out;
        for (const Lesson& lesson : all)
            if ((g_Subject.empty() || LessonSubject(lesson) == g_Subject) &&
                (g_Level.empty() || lesson.course->level == g_Level) &&
                MatchesSearch(lesson, needle))
                out.push_back(lesson);

        std::stable_sort(out.begin(), out.end(), [](const Lesson& a, const Lesson& b) {
            if (g_Sort == 1) return Lower(a.deck->name) < Lower(b.deck->name);
            if (g_Sort == 2) return LessonMinutes(*a.deck) < LessonMinutes(*b.deck);
            return Rank(a) < Rank(b);
        });
        return out;
    }

    // A dropdown of `values` with `all` on top, which means no filter.
    void FilterDropdown(const char* id, const char* all, vector<string> values, string& chosen, float x, float w) {
        std::sort(values.begin(), values.end());
        values.erase(std::unique(values.begin(), values.end()), values.end());

        vector<const char*> items = { all };
        int index = 0;
        for (const string& value : values) {
            if (value.empty())
                continue;
            items.push_back(value.c_str());
            if (value == chosen)
                index = (int)items.size() - 1;
        }

        ImGui::SetCursorScreenPos(At(x, 162));
        if (UI::Dropdown(id, index, items.data(), (int)items.size(), w * CurrentPage().sx))
            g_Page = 1;
        chosen = index == 0 ? "" : items[index];
    }

    void Filters(const vector<Lesson>& all) {
        ImGui::SetCursorScreenPos(At(31, 162));
        if (UI::TextField("##search", g_Search, 346.0f * CurrentPage().sx, "Search lessons, subjects, or concepts..."))
            g_Page = 1;

        vector<string> subjects, levels;
        for (const Lesson& lesson : all) {
            subjects.push_back(LessonSubject(lesson));
            levels.push_back(lesson.course->level);
        }
        FilterDropdown("##subject", "All subjects", subjects, g_Subject, 393, 140);
        FilterDropdown("##level", "Any difficulty", levels, g_Level, 547, 140);

        ImGui::SetCursorScreenPos(At(700, 162));
        if (UI::Dropdown("##sort", g_Sort, SortOptions, 3, 228.0f * CurrentPage().sx))
            g_Page = 1;
    }

    void EmptyMessage(const char* title, const char* text) {
        Box(31, 223, 897, 300, White, 12, true);
        LabelCentered(title, 479, 335, 21.0f, Ink, Font::Bold);
        LabelCentered(text, 479, 368, 12.0f, Gray);
    }
}

void SearchInExplore(const string& text) {
    g_Search = text;
    g_Subject.clear();
    g_Level.clear();
    g_Page = 1;
}

void ExploreDecksScreen(GLFWwindow* window) {
    BeginStudentPage("ExploreDecks", window, SidebarItem::Explore);

    bool import = PageHeader("Find your next \xE2\x80\x9C" "aha!\xE2\x80\x9D",
        "Interactive lessons for wherever your curiosity takes you.", true);
    string openCourse, openDeck;

    const vector<Lesson> all = AllLessons();
    Filters(all);
    const vector<Lesson> lessons = VisibleLessons(all);
    const int total = (int)lessons.size();

    if (all.empty()) {
        EmptyMessage("No lessons yet", "Import a .fractal course file and its lessons will show up here.");
        import |= Button("Import a deck", 392, 405, 175, 36, UI::ButtonKind::Primary);
    }
    else if (total == 0) {
        EmptyMessage("Nothing matches", "Try another search, subject or difficulty.");
    }
    else {
        const int pages = (total + PageSize - 1) / PageSize;
        g_Page = std::clamp(g_Page, 1, pages);
        const int start = (g_Page - 1) * PageSize;
        const int shown = std::min(PageSize, total - start);

        for (int i = 0; i < shown; i++) {
            const Lesson& lesson = lessons[start + i];
            if (LessonCard(lesson, 31.0f + 305.0f * (i % 3), 223.0f + 257.0f * (i / 3))) {
                openCourse = lesson.course->id;
                openDeck = lesson.deck->id;
            }
        }

        Label(std::to_string(shown) + " of " + Count(total, "lesson", "lessons"), 31, 756, 9.5f, Gray);
        if (pages > 1)
            g_Page = Pagination(ImVec2(928.0f * CurrentPage().sx, 756.0f * CurrentPage().sy), g_Page, pages, 0.62f);
    }

    // Last, because both change the lists used above.
    if (import)
        ImportDeckAction();
    else if (!openDeck.empty())
        OpenLessonAction(openCourse, openDeck);

    EndStudentPage();
}
