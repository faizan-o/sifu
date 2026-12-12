/* DeckStorage.cpp */

#include "DeckStorage.h"
#include "DeckFolders.h"
#include "Evaluator.h"
#include "../parser/CourseParser.h"
#include "../writer/CourseWriter.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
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

    // `subfolders`: also read the folders inside it (one level deep).
    vector<StoredCourse> ReadFolder(const string& folder, bool subfolders = false) {
        vector<StoredCourse> out;
        std::error_code ec;
        for (fs::directory_iterator it(fs::u8path(folder), ec), end; !ec && it != end; it.increment(ec)) {
            const fs::path file = it->path();
            std::error_code typeError;
            if (subfolders && it->is_directory(typeError)) {
                for (StoredCourse& stored : ReadFolder(file.u8string()))
                    out.push_back(std::move(stored));
                continue;
            }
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
    // `folder`. Never leaves that folder. Replaces a different image only when
    // `replace` is set. Returns how many could not be copied.
    int CopyImages(const TCourse& course, const fs::path& folder, bool replace = false) {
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
                const bool same = ReadBytes(source.u8string(), a) && ReadBytes(target.u8string(), b) && a == b;
                if (same || !replace) {
                    missing += !same;
                    continue;
                }
            }
            fs::create_directories(target.parent_path(), ec);
            if (!fs::copy_file(source, target, fs::copy_options::overwrite_existing, ec))
                missing++;
        }
        return missing;
    }

    // ---- Course ids ---------------------------------------------------------------
    //
    // New courses get a random id. Two different courses can still have the same
    // one, when a file was copied or its id typed by hand. One of them then gets
    // another id, worked out from these texts. It is always the same for the same
    // course, so a later version of it is still recognised.
    string OtherId(const string& id, const string& created, const string& title = "") {
        uint64_t hash = 14695981039346656037ull;               // FNV-1a
        for (char c : id + "\n" + created + "\n" + title) {
            hash ^= (unsigned char)c;
            hash *= 1099511628211ull;
        }
        string out;
        for (int shift = 60; shift >= 0; shift -= 4)
            out += "0123456789abcdef"[(hash >> shift) & 15];
        return out;
    }

    // Both were made at a known time, and not the same one.
    bool MadeApart(const TCourse& a, const TCourse& b) {
        return !a.created.empty() && !b.created.empty() && a.created != b.created;
    }

    // The text of a course file with another course_id. The rest stays as it is.
    string WithCourseId(const string& text, const string& id) {
        for (size_t start = 0; start < text.size(); ) {
            size_t end = text.find('\n', start);
            if (end == string::npos)
                end = text.size();
            size_t pos = text.find_first_not_of(" \t", start);
            const string key = "course_id";
            if (pos < end && text.compare(pos, key.size(), key) == 0) {
                pos = text.find_first_not_of(" \t", pos + key.size());
                if (pos < end && text[pos] == '=') {
                    if (end > start && text[end - 1] == '\r')
                        end--;
                    return text.substr(0, pos + 1) + " " + id + text.substr(end);
                }
            }
            start = end + 1;
        }
        return text;
    }

    // Courses put in decks/study by hand can share an id as well. Gives the later
    // ones their own, also in their files. Of two versions of one course only the
    // newest stays in the list.
    void SeparateIds(vector<StoredCourse>& courses) {
        vector<StoredCourse> out;
        const auto find = [&out](const string& id) {
            return std::find_if(out.begin(), out.end(), [&id](const StoredCourse& s) { return s.course.id == id; });
        };
        for (StoredCourse& stored : courses) {
            TCourse& course = stored.course;
            auto other = find(course.id);
            if (other != out.end() && (MadeApart(course, other->course) || course.title != other->course.title)) {
                // The ids ImportCourse gives, so the same course never shows up twice.
                const string id = MadeApart(course, other->course) ? OtherId(course.id, course.created)
                                                                   : OtherId(course.id, course.created, course.title);
                string text, error;
                if (!ReadBytes(stored.path, text) || !WriteFileSafely(stored.path, WithCourseId(text, id), error))
                    std::cerr << "[decks] " << stored.path << " keeps an id that is in use: " << error << "\n";
                course.id = id;
                other = find(id);
            }
            if (other == out.end())
                out.push_back(std::move(stored));
            else if (course.modified > other->course.modified)
                *other = std::move(stored);
        }
        courses = std::move(out);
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

    // A copy of another deck's file: from now on it is a deck of its own.
    for (const StoredCourse& other : CreatedDecks()) {
        if (exists && other.course.id == course.id && !fs::equivalent(fs::u8path(other.path), fs::u8path(path), ec)) {
            course.id = NewCourseId();
            course.created = CurrentTimestamp();
            break;
        }
    }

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
        g_Study.courses = ReadFolder(StudyFolder(), true);
        SeparateIds(g_Study.courses);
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

ImportResult ImportCourse(const string& sourcePath, SameId sameId) {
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

    // Which imported course is this a version of, if any?
    const TCourse& course = parsed.course;
    const string apartId = OtherId(course.id, course.created);
    const string copyId = OtherId(course.id, course.created, course.title);
    if (FindStudyCourse(apartId))
        result.courseId = apartId;         // it got this id when it was imported before
    else if (FindStudyCourse(copyId))
        result.courseId = copyId;
    else if (const StoredCourse* other = FindStudyCourse(course.id)) {
        if (MadeApart(course, other->course))
            result.courseId = apartId;
        else if (course.title != other->course.title) {
            if (sameId == SameId::Ask) {
                result.status = ImportStatus::SameIdAsOther;
                result.otherTitle = other->course.title;
                return result;
            }
            if (sameId == SameId::KeepBoth)
                result.courseId = copyId;
        }
    }
    const StoredCourse* existing = FindStudyCourse(result.courseId);
    if (result.courseId != course.id)
        text = WithCourseId(text, result.courseId);

    string oldText;
    if (existing && ReadBytes(existing->path, oldText) && oldText == text) {
        result.status = ImportStatus::AlreadyThere;
        return result;
    }

    // A course with images has a folder of its own, so that two courses can both
    // have an "images/ramp.png". Other courses are files in decks/study.
    const fs::path study = fs::u8path(StudyFolder());
    const string name = fs::u8path(sourcePath).stem().u8string();
    const string oldPath = existing ? existing->path : "";
    std::error_code ec;
    const bool ownFolder = existing && !fs::equivalent(fs::u8path(oldPath).parent_path(), study, ec);
    string target = oldPath;
    if (!course.assets.empty() && !ownFolder) {
        fs::path folder = study / fs::u8path(name);
        for (int n = 2; fs::exists(folder, ec); n++)
            folder = study / fs::u8path(name + "-" + std::to_string(n));
        target = FreePath(folder.u8string(), name);
    }
    else if (!existing)
        target = FreePath(study.u8string(), name);

    if (!WriteFileSafely(target, text, result.error))
        return result;

    result.missingImages = CopyImages(course, fs::u8path(target).parent_path(), true);
    result.status = existing ? ImportStatus::Updated : ImportStatus::Imported;
    if (existing && target != oldPath) {
        fs::remove(fs::u8path(oldPath), ec);      // moved to its own folder
    }
    g_Study.loaded = false;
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
