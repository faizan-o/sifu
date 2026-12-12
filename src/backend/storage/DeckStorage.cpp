/* DeckStorage.cpp */

#include "DeckStorage.h"
#include "DeckFolders.h"
#include "Evaluator.h"
#include "../parser/CourseParser.h"
#include "../writer/CourseWriter.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

using std::string;
using std::vector;
namespace fs = std::filesystem;

namespace {
    const char* const Extension = ".fractal";

    struct Cache {
        bool loaded = false;
        vector<StoredCourse> courses;
    };
    Cache g_Created;
    Cache g_Study;

    string Lower(string s) {
        for (char& c : s)
            c = (char)std::tolower((unsigned char)c);
        return s;
    }

    // The program's own files in decks/study, which are not courses.
    bool IsReserved(const fs::path& file) {
        const string name = Lower(file.filename().u8string());
        return name == EvaluatorFileName || name == ProgressFileName;
    }

    vector<StoredCourse> ReadFolder(const string& folder) {
        vector<StoredCourse> out;
        std::error_code ec;
        for (fs::directory_iterator it(fs::u8path(folder), ec), end; !ec && it != end; it.increment(ec)) {
            const fs::path file = it->path();
            std::error_code typeError;
            if (!it->is_regular_file(typeError) || Lower(file.extension().u8string()) != Extension || IsReserved(file))
                continue;

            CourseParseResult result = LoadCourseFile(file.u8string());
            if (result.ok)
                out.push_back({ file.u8string(), std::move(result.course) });
            else
                for (const ParseMessage& m : result.errors)
                    std::cerr << "[decks] " << file.u8string() << ": " << FormatParseMessage(m) << "\n";
        }
        return out;
    }

    // "Forces & Motion!" -> "forces-motion"
    string FileNameFor(const string& title) {
        string name;
        for (char c : title) {
            if (std::isalnum((unsigned char)c) && (unsigned char)c < 128)
                name += (char)std::tolower((unsigned char)c);
            else if (!name.empty() && name.back() != '-')
                name += '-';
        }
        name = name.substr(0, 60);
        while (!name.empty() && name.back() == '-')
            name.pop_back();
        return name.empty() ? "deck" : name;
    }

    // First free path: name.fractal, name-2.fractal, name-3.fractal, ...
    string FreePath(const string& folder, const string& name) {
        for (int n = 1; ; n++) {
            const fs::path file = fs::u8path(folder) /
                fs::u8path(name + (n == 1 ? "" : "-" + std::to_string(n)) + Extension);
            std::error_code ec;
            if (!fs::exists(file, ec) && !IsReserved(file))
                return file.u8string();
        }
    }

    // True when `path` is already called `name` or `name-<number>`.
    bool IsNamedAfter(const string& path, const string& name) {
        const string stem = fs::u8path(path).stem().u8string();
        if (stem == name)
            return true;
        if (stem.size() < name.size() + 2 || stem.compare(0, name.size() + 1, name + "-") != 0)
            return false;
        return std::all_of(stem.begin() + name.size() + 1, stem.end(),
            [](char c) { return c >= '0' && c <= '9'; });
    }

    bool ReadBytes(const string& path, string& out) {
        std::ifstream file(fs::u8path(path), std::ios::binary);
        if (!file)
            return false;
        out.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
        return !file.bad();
    }

    bool IsImage(const fs::path& file) {
        const string type = Lower(file.extension().u8string());
        return type == ".png" || type == ".jpg" || type == ".jpeg" || type == ".bmp" || type == ".gif";
    }

    // Copies the images a course uses to the same place next to its copy in
    // `folder`. Never leaves that folder and never replaces a different file.
    // Returns how many could not be copied.
    int CopyImages(const TCourse& course, const fs::path& folder) {
        int missing = 0;
        for (const TAsset& asset : course.assets) {
            const fs::path relative = fs::u8path(asset.path).lexically_normal();
            if (relative.is_absolute())
                continue;              // opened from where it is

            std::error_code ec;
            // Pictures picked in the designer are relative to the program, not to the deck.
            fs::path source = fs::u8path(asset.resolvedPath);
            if (!fs::exists(source, ec))
                source = fs::current_path(ec) / relative;

            const bool inside = !relative.empty() && !relative.has_root_path() && *relative.begin() != "..";
            if (!inside || !IsImage(relative) || !fs::is_regular_file(source, ec)) {
                missing++;
                continue;
            }

            const fs::path target = folder / relative;
            if (fs::exists(target, ec)) {
                string a, b;
                if (!ReadBytes(source.u8string(), a) || !ReadBytes(target.u8string(), b) || a != b)
                    missing++;
                continue;
            }
            fs::create_directories(target.parent_path(), ec);
            if (!fs::copy_file(source, target, ec))
                missing++;
        }
        return missing;
    }

    TDeck* FirstDeck(TCourse& course) {
        for (TModule& module : course.modules)
            if (!module.decks.empty())
                return &module.decks.front();
        return nullptr;
    }

    // A course file holding one module with one empty deck.
    TCourse NewDeckCourse() {
        TCourse course;
        course.id = NewCourseId();
        course.created = CurrentTimestamp();

        TModule module;
        module.id = "m" + std::to_string(course.nextId++);
        TDeck deck;
        deck.id = "d" + std::to_string(course.nextId++);
        module.decks.push_back(deck);
        course.modules.push_back(module);
        return course;
    }

    bool LoadForEditing(const string& path, TCourse& course, string& error) {
        CourseParseResult result = LoadCourseFile(path);
        if (!result.ok) {
            error = result.errors.empty() ? "could not read " + path : FormatParseMessage(result.errors.front());
            return false;
        }
        course = std::move(result.course);
        if (!FirstDeck(course)) {
            error = "there is no deck in " + path;
            return false;
        }
        return true;
    }
}

void PrepareDeckStorage() {
    CreatedFolder();
    string error;
    if (!EnsureEvaluatorFile(error))
        std::cerr << "[decks] " << error << "\n";
}

// ---- decks/created ---------------------------------------------------------

const vector<StoredCourse>& CreatedDecks() {
    if (!g_Created.loaded) {
        g_Created.loaded = true;
        g_Created.courses = ReadFolder(CreatedFolder());
        // "2026-12-10T09:30:00Z" sorts by date as plain text.
        std::stable_sort(g_Created.courses.begin(), g_Created.courses.end(),
            [](const StoredCourse& a, const StoredCourse& b) { return a.course.modified > b.course.modified; });
    }
    return g_Created.courses;
}

bool CreateDeck(const string& name, string& path, string& error) {
    TDeck deck;
    deck.name = name;
    path.clear();
    return SaveDeck(path, deck, error);
}

bool LoadDeck(const string& path, TDeck& deck, string& error) {
    TCourse course;
    if (!LoadForEditing(path, course, error))
        return false;

    deck = *FirstDeck(course);
    deck.nextId = course.nextId;     // new cards get ids nothing else in the file uses
    return true;
}

bool SaveDeck(string& path, TDeck& deck, string& error) {
    std::error_code ec;
    const bool exists = !path.empty() && fs::exists(fs::u8path(path), ec);

    // Start from the file, so anything the designer does not edit is kept.
    TCourse course;
    if (!exists)
        course = NewDeckCourse();
    else if (!LoadForEditing(path, course, error))
        return false;

    if (deck.name.find_first_not_of(" \t") == string::npos)
        deck.name = "Untitled deck";

    TDeck& stored = *FirstDeck(course);
    deck.id = stored.id;
    stored = deck;

    course.nextId = std::max(course.nextId, deck.nextId);
    for (const TCard& card : deck.cards)
        course.nextId = std::max(course.nextId, card.id + 1);
    deck.nextId = course.nextId;

    course.category = deck.category;
    course.level = deck.level;
    course.modified = CurrentTimestamp();
    if (DeckCount(course) == 1) {
        course.title = deck.name;
        course.description = deck.description;
        for (TModule& module : course.modules)
            if (!module.decks.empty())
                module.title = deck.name;
    }

    const string name = FileNameFor(deck.name);
    const string target = exists && IsNamedAfter(path, name) ? path : FreePath(CreatedFolder(), name);
    if (!SaveCourseFile(course, target, error))
        return false;

    // Renamed: the deck is safely in its new file, so the old one can go.
    if (exists && target != path)
        fs::remove(fs::u8path(path), ec);

    path = target;
    g_Created.loaded = false;
    return true;
}

bool DeleteDeck(const string& path, string& error) {
    std::error_code ec;
    fs::remove(fs::u8path(path), ec);
    g_Created.loaded = false;
    if (ec)
        error = "could not delete " + path + ": " + ec.message();
    return !ec;
}

bool ExportDeck(const string& path, const string& destination, string& error) {
    std::error_code ec;
    if (fs::equivalent(fs::u8path(path), fs::u8path(destination), ec))
        return true;     // exported onto itself: nothing to do

    string text;
    if (!ReadBytes(path, text)) {
        error = "could not read " + path;
        return false;
    }
    if (!WriteFileSafely(destination, text, error))
        return false;

    const CourseParseResult parsed = LoadCourseFile(path);
    if (parsed.ok)
        CopyImages(parsed.course, fs::u8path(destination).parent_path());
    return true;
}

// ---- decks/study -----------------------------------------------------------

const vector<StoredCourse>& StudyCourses() {
    if (!g_Study.loaded) {
        g_Study.loaded = true;
        g_Study.courses = ReadFolder(StudyFolder());
        std::stable_sort(g_Study.courses.begin(), g_Study.courses.end(),
            [](const StoredCourse& a, const StoredCourse& b) { return Lower(a.course.title) < Lower(b.course.title); });
    }
    return g_Study.courses;
}

const StoredCourse* FindStudyCourse(const string& courseId) {
    for (const StoredCourse& stored : StudyCourses())
        if (stored.course.id == courseId)
            return &stored;
    return nullptr;
}

ImportResult ImportCourse(const string& sourcePath) {
    ImportResult result;

    // Only copy what Study Mode can open.
    const CourseParseResult parsed = LoadCourseFile(sourcePath);
    if (!parsed.ok) {
        result.error = parsed.errors.empty() ? "it is not a Fractal course file"
                                             : FormatParseMessage(parsed.errors.front());
        return result;
    }
    result.courseId = parsed.course.id;
    result.title = parsed.course.title;

    string text;
    if (!ReadBytes(sourcePath, text)) {
        result.error = "could not read " + sourcePath;
        return result;
    }

    string target;
    ImportStatus status = ImportStatus::Imported;
    if (const StoredCourse* existing = FindStudyCourse(parsed.course.id)) {
        string oldText;
        if (ReadBytes(existing->path, oldText) && oldText == text) {
            result.status = ImportStatus::AlreadyThere;
            return result;
        }
        target = existing->path;
        status = ImportStatus::Updated;
    }
    else {
        target = FreePath(StudyFolder(), fs::u8path(sourcePath).stem().u8string());
    }

    if (!WriteFileSafely(target, text, result.error))
        return result;

    result.missingImages = CopyImages(parsed.course, fs::u8path(StudyFolder()));
    g_Study.loaded = false;
    result.status = status;
    return result;
}

// ---- Small helpers for the screens -------------------------------------------

int CardCount(const TCourse& course) {
    int count = 0;
    for (const TModule& module : course.modules)
        for (const TDeck& deck : module.decks)
            count += (int)deck.cards.size();
    return count;
}

int DeckCount(const TCourse& course) {
    int count = 0;
    for (const TModule& module : course.modules)
        count += (int)module.decks.size();
    return count;
}

int EstimateMinutes(const TCourse& course) {
    int minutes = 0;
    for (const TModule& module : course.modules)
        for (const TDeck& deck : module.decks)
            for (const TCard& card : deck.cards)
                minutes += card.type == CardType::Ordering ? 3 : 2;
    return minutes;
}
