/* Profile.h
 *
 * Who is using the program: decks/profile.fractal. Only on this computer, and
 * not a login. Without a name the app shows the name screen first (router.cpp).
 */
#pragma once

#include <string>

inline constexpr int MaxNameLength = 40;      // characters

struct StudentProfile {
    std::string name;                         // "" = not asked yet
    std::string about = "Student";
    int weeklyGoalMinutes = 360;
};

const StudentProfile& Profile();
bool HasName();
std::string FirstName();

// Spaces at the ends removed, at most MaxNameLength characters. "" when
// nothing is left, so the name cannot be used.
std::string CleanName(const std::string& name);

// Uses the profile from now on and writes it to the file. Returns false and
// fills `error` when the file could not be written.
bool SaveProfile(const StudentProfile& profile, std::string& error);
