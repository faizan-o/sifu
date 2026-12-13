/* Progress.cpp */

#include "Progress.h"
#include "DeckFolders.h"
#include "DeckStorage.h"
#include "Evaluator.h"
#include "../parser/CourseTokenizer.h"
#include "../writer/CourseWriter.h"

#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>

using std::set;
using std::string;
using std::vector;
namespace fs = std::filesystem;

namespace {
    struct Data {
        bool loaded = false;
        bool changed = false;
        std::map<string, double> days;        // "2026-12-12" -> seconds
        vector<LessonProgress> lessons;
    };
    Data g_Data;

    string ProgressPath() {
        return (fs::u8path(StudyFolder()) / ProgressFileName).u8string();
    }

    std::tm LocalDay(int offset) {
        const std::time_t now = std::time(nullptr);
        std::tm day{};
#ifdef _WIN32
        localtime_s(&day, &now);
#else
        localtime_r(&now, &day);
#endif
        if (offset != 0) {
            day.tm_mday += offset;
            day.tm_hour = 12;       // stays on the right day when the clocks change
            day.tm_isdst = -1;
            std::mktime(&day);
        }
        return day;
    }

    string Format(const std::tm& time, const char* format) {
        char buffer[32];
        std::strftime(buffer, sizeof(buffer), format, &time);
        return buffer;
    }

    string Now() { return Format(LocalDay(0), "%Y-%m-%d %H:%M:%S"); }

    // ---- Reading -------------------------------------------------------------

    // "c3 c4" -> {3, 4}
    set<int> ReadIds(const string& value) {
        set<int> ids;
        std::istringstream in(value);
        for (string word; in >> word; )
            if (word.size() > 1 && word[0] == 'c')
                ids.insert(std::atoi(word.c_str() + 1));
        return ids;
    }

    void ReadLessonLine(LessonProgress& p, const string& key, const string& value) {
        if (key == "course_id")         p.courseId = value;
        else if (key == "deck_id")      p.deckId = value;
        else if (key == "current")      p.current = value.size() > 1 ? std::atoi(value.c_str() + 1) : -1;
        else if (key == "done")         p.done = ReadIds(value);
        else if (key == "correct")      p.correct = ReadIds(value);
        else if (key == "wrong")        p.wrong = ReadIds(value);
        else if (key == "seconds")      p.seconds = std::max(0, std::atoi(value.c_str()));
        else if (key == "started")      p.started = value;
        else if (key == "last_studied") p.lastStudied = value;
        else if (key == "completed")    p.completed = value;
        else if (key == "score")        p.score = std::clamp(std::atoi(value.c_str()), -1, 100);
    }

    void ReadDayLine(Data& data, const string& key, const string& value) {
        if (key == "day") {            // "2026-12-12 | 840"
            const size_t bar = value.find('|');
            if (bar != string::npos && value.size() >= 10)
                data.days[value.substr(0, 10)] = std::max(0, std::atoi(value.c_str() + bar + 1));
        }
    }

    Data& Load() {
        if (g_Data.loaded)
            return g_Data;
        g_Data.loaded = true;

        const fs::path path = fs::u8path(ProgressPath());
        string text;
        {
            std::ifstream file(path, std::ios::binary);
            if (!file)
                return g_Data;         // first run
            text.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
        }

        vector<ParseMessage> errors;
        const vector<Token> tokens = TokenizeCourse(text, errors);
        if (!errors.empty()) {
            // Keep a copy, because the next save replaces the file.
            std::error_code ec;
            fs::copy_file(path, fs::u8path(ProgressPath() + ".unreadable"), fs::copy_options::overwrite_existing, ec);
            std::cerr << "[decks] " << ProgressFileName << ", line " << errors.front().line << ": " << errors.front().text << "\n";
        }

        // Older files call a deck "Lesson".
        const auto isDeck = [](const Token& token) { return token.kind == "Deck" || token.kind == "Lesson"; };
        bool inLesson = false;
        for (const Token& token : tokens) {
            if (token.type == TokenType::Begin && isDeck(token)) {
                g_Data.lessons.emplace_back();
                g_Data.lessons.back().title = token.text;
                inLesson = true;
            }
            else if (token.type == TokenType::End && isDeck(token)) {
                inLesson = false;
            }
            else if (token.type == TokenType::Property) {
                if (inLesson) ReadLessonLine(g_Data.lessons.back(), token.text, token.value);
                else          ReadDayLine(g_Data, token.text, token.value);
            }
        }
        return g_Data;
    }

    // ---- Writing ---------------------------------------------------------------

    string Title(const string& s) {
        string out;
        for (char c : s) {
            if (c == '"' || c == '\\') out += '\\';
            out += (c == '\n' || c == '\r') ? ' ' : c;
        }
        return out;
    }

    string Value(const string& s) {
        string out;
        for (char c : s) {
            if (c == '\\')      out += "\\\\";
            else if (c == '\n') out += "\\n";
            else                out += c;
        }
        return out;
    }

    string Ids(const set<int>& ids) {
        string out;
        for (int id : ids)
            out += (out.empty() ? "c" : " c") + std::to_string(id);
        return out;
    }

    string ToText(const Data& data) {
        std::ostringstream out;
        out << "Fractal 1\n// Saved by Fractal: what the student has done so far.\n\n"
            << "#Begin Progress \"Learning progress\"\n";
        for (const auto& day : data.days)
            out << "day = " << day.first << " | " << (int)day.second << "\n";

        for (const LessonProgress& p : data.lessons) {
            out << "\n    #Begin Deck \"" << Title(p.title) << "\"\n"
                << "    course_id = " << Value(p.courseId) << "\n"
                << "    deck_id = " << p.deckId << "\n";
            if (p.current >= 0)       out << "    current = c" << p.current << "\n";
            if (!p.done.empty())      out << "    done = " << Ids(p.done) << "\n";
            if (!p.correct.empty())   out << "    correct = " << Ids(p.correct) << "\n";
            if (!p.wrong.empty())     out << "    wrong = " << Ids(p.wrong) << "\n";
            out << "    seconds = " << (int)p.seconds << "\n"
                << "    started = " << p.started << "\n"
                << "    last_studied = " << p.lastStudied << "\n";
            if (!p.completed.empty()) out << "    completed = " << p.completed << "\n    score = " << p.score << "\n";
            out << "    #End Deck\n";
        }
        out << "\n#End Progress\n";
        return out.str();
    }

    LessonProgress* Find(const string& courseId, const string& deckId) {
        for (LessonProgress& p : Load().lessons)
            if (p.courseId == courseId && p.deckId == deckId)
                return &p;
        return nullptr;
    }

    // The lesson's record, made if it is new, and marked as studied just now.
    LessonProgress& Touch(const Lesson& lesson) {
        Data& data = Load();
        data.changed = true;
        LessonProgress* p = Find(lesson.course->id, lesson.deck->id);
        if (!p) {
            data.lessons.emplace_back();
            p = &data.lessons.back();
            p->courseId = lesson.course->id;
            p->deckId = lesson.deck->id;
            p->started = Now();
        }
        p->title = lesson.deck->name;
        p->lastStudied = Now();
        return *p;
    }

    int FinishedCards(const LessonProgress& p, const TDeck& deck) {
        int done = 0;
        for (const TCard& card : deck.cards)
            done += (int)p.done.count(card.id);
        return done;
    }

    void Report(const string& error) { std::cerr << "[decks] " << error << "\n"; }

    void CompleteLesson(const Lesson& lesson) {
        LessonProgress& p = Touch(lesson);
        p.completed = Now();
        p.score = LessonScore(p);

        // The course is no longer being taken once all its lessons were finished.
        for (const TModule& module : lesson.course->modules)
            for (const TDeck& deck : module.decks) {
                const LessonProgress* other = Find(lesson.course->id, deck.id);
                if (!deck.cards.empty() && (!other || other->completed.empty()))
                    return;
            }
        string error;
        if (!StopCourse(lesson.course->id, error))
            Report(error);
    }

    // Marks the card, and the lesson once this was its last open card.
    void MarkDone(const Lesson& lesson, int cardId) {
        const bool wasComplete = LessonPercent(lesson) == 100;
        Touch(lesson).done.insert(cardId);
        if (!wasComplete && LessonPercent(lesson) == 100)
            CompleteLesson(lesson);
    }
}

// ---- Lessons ---------------------------------------------------------------

vector<Lesson> AllLessons() {
    vector<Lesson> out;
    for (const StoredCourse& stored : StudyCourses())
        for (const TModule& module : stored.course.modules)
            for (const TDeck& deck : module.decks)
                out.push_back({ &stored.course, &deck });
    return out;
}

bool FindLesson(const string& courseId, const string& deckId, Lesson& out) {
    for (const Lesson& lesson : AllLessons()) {
        if (lesson.course->id == courseId && lesson.deck->id == deckId) {
            out = lesson;
            return true;
        }
    }
    return false;
}

const LessonProgress* FindProgress(const Lesson& lesson) { return Find(lesson.course->id, lesson.deck->id); }
const vector<LessonProgress>& AllProgress() { return Load().lessons; }

bool IsDeckPassed(const Lesson& lesson) {
    const LessonProgress* p = FindProgress(lesson);
    return p && !p->completed.empty();
}

bool IsDeckUnlocked(const Lesson& lesson) {
    if (FindProgress(lesson))
        return true;
    for (const TModule& module : lesson.course->modules)
        for (const TDeck& deck : module.decks) {
            if (&deck == lesson.deck)
                return true;
            if (!deck.cards.empty() && !IsDeckPassed({ lesson.course, &deck }))
                return false;
        }
    return true;
}

bool NextDeck(const TCourse& course, Lesson& out) {
    for (const TModule& module : course.modules)
        for (const TDeck& deck : module.decks)
            if (!deck.cards.empty() && !IsDeckPassed({ &course, &deck })) {
                out = { &course, &deck };
                return true;
            }
    return false;
}

int CoursePercent(const TCourse& course) {
    int cards = 0, done = 0;
    for (const TModule& module : course.modules)
        for (const TDeck& deck : module.decks) {
            cards += (int)deck.cards.size();
            if (const LessonProgress* p = Find(course.id, deck.id))
                done += FinishedCards(*p, deck);
        }
    return cards == 0 ? 0 : done * 100 / cards;
}

bool IsCourseStarted(const TCourse& course) {
    for (const TModule& module : course.modules)
        for (const TDeck& deck : module.decks)
            if (Find(course.id, deck.id))
                return true;
    return false;
}

bool IsCourseFinished(const TCourse& course) {
    Lesson next;
    return IsCourseStarted(course) && !NextDeck(course, next);
}

int LessonPercent(const Lesson& lesson) {
    const LessonProgress* p = FindProgress(lesson);
    if (!p || lesson.deck->cards.empty())
        return 0;
    return FinishedCards(*p, *lesson.deck) * 100 / (int)lesson.deck->cards.size();
}

bool IsLessonStarted(const Lesson& lesson) {
    const LessonProgress* p = FindProgress(lesson);
    // A finished lesson that was restarted counts again once a card is done.
    return p && LessonPercent(lesson) < 100 && (p->completed.empty() || !p->done.empty());
}

bool IsLessonCompleted(const Lesson& lesson) {
    const LessonProgress* p = FindProgress(lesson);
    return p && !p->completed.empty() && LessonPercent(lesson) == 100;
}

int ResumeCard(const Lesson& lesson) {
    const vector<TCard>& cards = lesson.deck->cards;
    const LessonProgress* p = FindProgress(lesson);
    if (!p)
        return 0;
    for (int i = 0; i < (int)cards.size(); i++)
        if (cards[i].id == p->current)
            return i;
    for (int i = 0; i < (int)cards.size(); i++)      // that card was removed from the course
        if (!p->done.count(cards[i].id))
            return i;
    return 0;
}

vector<Lesson> LessonsInProgress() {
    vector<Lesson> out;
    for (const Lesson& lesson : AllLessons())
        if (IsLessonStarted(lesson))
            out.push_back(lesson);
    std::stable_sort(out.begin(), out.end(), [](const Lesson& a, const Lesson& b) {
        return FindProgress(a)->lastStudied > FindProgress(b)->lastStudied; });
    return out;
}

vector<const LessonProgress*> CompletedLessons() {
    vector<const LessonProgress*> out;
    for (const LessonProgress& p : Load().lessons)
        if (!p.completed.empty())
            out.push_back(&p);
    std::stable_sort(out.begin(), out.end(), [](const LessonProgress* a, const LessonProgress* b) {
        return a->completed > b->completed; });
    return out;
}

int LessonMinutes(const TDeck& deck) {
    int minutes = 0;
    for (const TCard& card : deck.cards)
        minutes += card.type == CardType::Ordering || card.type == CardType::FillBlank || card.type == CardType::Grid || card.type == CardType::Predict || card.type == CardType::Circuit ? 3 : card.type == CardType::TimeBomb ? (card.bombSeconds + 59) / 60 : 2;
    return minutes;
}

int LessonScore(const LessonProgress& p) {
    const int answered = (int)(p.correct.size() + p.wrong.size());
    return answered == 0 ? -1 : (int)p.correct.size() * 100 / answered;
}

int AverageScore(const string& from) {
    int sum = 0, count = 0;
    for (const LessonProgress* p : CompletedLessons()) {
        if (p->score >= 0 && p->completed >= from) {
            sum += p->score;
            count++;
        }
    }
    return count == 0 ? -1 : sum / count;
}

int OverallPercent() {
    int cards = 0, done = 0;
    for (const Lesson& lesson : AllLessons()) {
        cards += (int)lesson.deck->cards.size();
        if (const LessonProgress* p = FindProgress(lesson))
            done += FinishedCards(*p, *lesson.deck);
    }
    return cards == 0 ? 0 : done * 100 / cards;
}

// ---- While studying ----------------------------------------------------------

void StartLesson(const Lesson& lesson) {
    Touch(lesson);
    string error;
    const vector<string>& taken = CoursesInProgress();
    if ((taken.empty() || taken.back() != lesson.course->id) && !StartCourse(lesson.course->id, error))
        Report(error);
}

void RestartLesson(const Lesson& lesson) {
    LessonProgress& p = Touch(lesson);
    p.current = -1;
    p.done.clear();
    p.correct.clear();
    p.wrong.clear();
    p.seconds = 0.0;
}

void SetCurrentCard(const Lesson& lesson, int cardId) { Touch(lesson).current = cardId; }
void FinishCard(const Lesson& lesson, int cardId) { MarkDone(lesson, cardId); }

void RecordAnswer(const Lesson& lesson, int cardId, bool correct) {
    LessonProgress& p = Touch(lesson);
    if (!p.correct.count(cardId) && !p.wrong.count(cardId))
        (correct ? p.correct : p.wrong).insert(cardId);
    MarkDone(lesson, cardId);
}

void AddStudyTime(const Lesson& lesson, double seconds) {
    LessonProgress& p = Touch(lesson);
    if (LessonPercent(lesson) < 100)       // looking back at a finished lesson is not added to it
        p.seconds += seconds;
    Load().days[DayString(0)] += seconds;
}

bool SaveProgress(string& error) {
    if (!g_Data.loaded || !g_Data.changed)
        return true;
    if (!WriteFileSafely(ProgressPath(), ToText(g_Data), error))
        return false;
    g_Data.changed = false;
    return true;
}

// ---- Study time ----------------------------------------------------------------

string DayString(int offset) { return Format(LocalDay(offset), "%Y-%m-%d"); }

int DayOfWeek() { return (LocalDay(0).tm_wday + 6) % 7; }

double SecondsStudiedOn(const string& day) {
    const auto it = Load().days.find(day);
    return it == g_Data.days.end() ? 0.0 : it->second;
}

double SecondsStudiedThisWeek() {
    double total = 0.0;
    for (int i = 0; i <= DayOfWeek(); i++)
        total += SecondsStudiedOn(DayString(-i));
    return total;
}

int StreakDays() {
    int day = SecondsStudiedOn(DayString(0)) >= 1.0 ? 0 : -1;    // today can still be added
    int streak = 0;
    for (; SecondsStudiedOn(DayString(day)) >= 1.0; day--)
        streak++;
    return streak;
}
