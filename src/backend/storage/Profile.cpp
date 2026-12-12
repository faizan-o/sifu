/* Profile.cpp */

#include "Profile.h"
#include "DeckFolders.h"
#include "../parser/CourseTokenizer.h"
#include "../writer/CourseWriter.h"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

using std::string;
namespace fs = std::filesystem;

namespace {
    bool g_Loaded = false;
    StudentProfile g_Profile;

    string ProfilePath() { return (fs::u8path(DecksFolder()) / ProfileFileName).u8string(); }

    // One line without characters that mean something in the file, cut after
    // `maxLength` characters.
    string CleanLine(const string& text, int maxLength) {
        string out;
        int length = 0;
        for (char c : text) {
            const unsigned char byte = static_cast<unsigned char>(c);
            const bool startsCharacter = (byte & 0xC0) != 0x80;      // not the rest of a UTF-8 character
            if (startsCharacter && ++length > maxLength)
                break;
            out += (byte < 32 || c == '\\') ? ' ' : c;
        }
        const size_t first = out.find_first_not_of(' ');
        return first == string::npos ? "" : out.substr(first, out.find_last_not_of(' ') - first + 1);
    }

    // Reads the profile lines of a file. False when the file does not exist.
    bool ReadProfile(const string& path, StudentProfile& profile) {
        std::ifstream file(fs::u8path(path), std::ios::binary);
        if (!file)
            return false;
        const string text{ std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>() };

        std::vector<ParseMessage> errors;
        int depth = 0;
        for (const Token& token : TokenizeCourse(text, errors)) {
            if (token.type == TokenType::Begin)    depth++;
            else if (token.type == TokenType::End) depth--;
            else if (token.type == TokenType::Property && depth == 1) {
                if (token.text == "name")             profile.name = CleanName(token.value);
                else if (token.text == "about")       profile.about = CleanLine(token.value, 80);
                else if (token.text == "weekly_goal") profile.weeklyGoalMinutes = std::clamp(std::atoi(token.value.c_str()), 1, 10080);
            }
        }
        if (!errors.empty())
            std::cerr << "[decks] " << path << ", line " << errors.front().line << ": " << errors.front().text << "\n";
        return true;
    }

    void Load() {
        if (g_Loaded)
            return;
        g_Loaded = true;
        if (ReadProfile(ProfilePath(), g_Profile))
            return;

        // Older versions kept these lines in progress.fractal, with "Maya Chen"
        // until the name was changed. Move them to their own file.
        const string oldPath = (fs::u8path(StudyFolder()) / ProgressFileName).u8string();
        if (!ReadProfile(oldPath, g_Profile))
            return;
        if (g_Profile.name == "Maya Chen")
            g_Profile.name.clear();
        string error;
        if (HasName() && !SaveProfile(g_Profile, error))
            std::cerr << "[decks] " << error << "\n";
    }
}

const StudentProfile& Profile() {
    Load();
    return g_Profile;
}

bool HasName() { return !Profile().name.empty(); }

string FirstName() { return Profile().name.substr(0, Profile().name.find(' ')); }

string CleanName(const string& name) { return CleanLine(name, MaxNameLength); }

bool SaveProfile(const StudentProfile& profile, string& error) {
    g_Loaded = true;
    const StudentProfile clean{ CleanName(profile.name), CleanLine(profile.about, 80), profile.weeklyGoalMinutes };
    g_Profile = clean;
    return WriteFileSafely(ProfilePath(),
        "Fractal 1\n// Saved by Fractal: who is using the program on this computer.\n\n"
        "#Begin Profile \"Student\"\n"
        "name = " + clean.name + "\n"
        "about = " + clean.about + "\n"
        "weekly_goal = " + std::to_string(clean.weeklyGoalMinutes) + "\n"
        "#End Profile\n", error);
}
