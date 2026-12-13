/* ExploreDecksScreen.cpp
 *
 * Every course in decks/study, with search and filters. A course opens as a path.
 */
#include "ExploreDecksScreen.h"
#include "../../actions/DeckActions.h"
#include "../../components/student/StudentWidgets.h"
#include "../../components/shared/pagination/Pagination.h"
#include "../../../backend/storage/DeckStorage.h"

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

    string Subject(const TCourse& course) { return course.category.empty() ? "General" : course.category; }

    // Looks in the course and the names of its modules and decks.
    bool MatchesSearch(const TCourse& course, const string& needle) {
        if (needle.empty())
            return true;
        string text = course.title + "\n" + course.description + "\n" + course.author + "\n" + Subject(course);
        for (const TModule& module : course.modules) {
            text += "\n" + module.title;
            for (const TDeck& deck : module.decks)
                text += "\n" + deck.name;
        }
        return Lower(text).find(needle) != string::npos;
    }

    // Started courses first, then new ones, finished ones last.
    int Rank(const TCourse& course) {
        return IsCourseFinished(course) ? 2 : IsCourseStarted(course) ? 0 : 1;
    }

    vector<const TCourse*> VisibleCourses() {
        const string needle = Lower(g_Search);
        vector<const TCourse*> out;
        for (const StoredCourse& stored : StudyCourses()) {
            const TCourse& course = stored.course;
            if ((g_Subject.empty() || Subject(course) == g_Subject) &&
                (g_Level.empty() || course.level == g_Level) &&
                MatchesSearch(course, needle))
                out.push_back(&course);
        }

        std::stable_sort(out.begin(), out.end(), [](const TCourse* a, const TCourse* b) {
            if (g_Sort == 1) return Lower(a->title) < Lower(b->title);
            if (g_Sort == 2) return EstimateMinutes(*a) < EstimateMinutes(*b);
            return Rank(*a) < Rank(*b);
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

    void Filters() {
        ImGui::SetCursorScreenPos(At(31, 162));
        if (UI::TextField("##search", g_Search, 346.0f * CurrentPage().sx, "Search courses, modules, or decks..."))
            g_Page = 1;

        vector<string> subjects, levels;
        for (const StoredCourse& stored : StudyCourses()) {
            subjects.push_back(Subject(stored.course));
            levels.push_back(stored.course.level);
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
        "Interactive courses for wherever your curiosity takes you.", true);
    string open;

    Filters();
    const vector<const TCourse*> courses = VisibleCourses();
    const int total = (int)courses.size();

    if (StudyCourses().empty()) {
        EmptyMessage("No courses yet", "Import a .fractal course file and it will show up here.");
        import |= Button("Import a course", 392, 405, 175, 36, UI::ButtonKind::Primary);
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
            const TCourse& course = *courses[start + i];
            if (CourseCard(course, 31.0f + 305.0f * (i % 3), 223.0f + 257.0f * (i / 3)))
                open = course.id;
        }

        Label(std::to_string(shown) + " of " + Count(total, "course", "courses"), 31, 756, 9.5f, Gray);
        if (pages > 1)
            g_Page = Pagination(ImVec2(928.0f * CurrentPage().sx, 756.0f * CurrentPage().sy), g_Page, pages, 0.62f);
    }

    // Last, because both change the lists used above.
    if (import)
        ImportDeckAction();
    else if (!open.empty())
        OpenCoursePathAction(open);

    EndStudentPage();
}
