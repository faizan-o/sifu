/* DeckFolders.cpp */

#include "DeckFolders.h"

#include <filesystem>
#include <iostream>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

namespace fs = std::filesystem;

namespace {
    // The folder Fractal.exe is in. Not the working folder: that one changes with
    // how the program is started (run.cmd, double click, Visual Studio).
    fs::path ProgramFolder() {
#ifdef _WIN32
        wchar_t path[4096];
        const DWORD length = GetModuleFileNameW(nullptr, path, 4096);
        if (length > 0 && length < 4096)
            return fs::path(path).parent_path();
#endif
        std::error_code ec;
        return fs::current_path(ec);
    }

    std::string EnsureFolder(const char* name) {
        const fs::path folder = ProgramFolder() / "decks" / name;
        std::error_code ec;
        fs::create_directories(folder, ec);     // does nothing if it is already there
        if (ec)
            std::cerr << "[decks] could not create " << folder.u8string() << ": " << ec.message() << "\n";
        return folder.u8string();
    }
}

std::string DecksFolder()   { return EnsureFolder(""); }
std::string CreatedFolder() { return EnsureFolder("created"); }
std::string StudyFolder()   { return EnsureFolder("study"); }
