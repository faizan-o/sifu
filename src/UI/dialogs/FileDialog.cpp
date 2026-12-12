/* FileDialog.cpp */

#include "FileDialog.h"

#include <filesystem>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>

namespace fs = std::filesystem;

namespace {
    const wchar_t* const Filter = L"Fractal course (*.fractal)\0*.fractal\0All files (*.*)\0*.*\0";

    bool Run(bool save, const std::wstring& name, std::string& path) {
        wchar_t file[4096] = L"";
        name.copy(file, 4000);

        // The dialog changes the working folder, and assets/ is loaded relative to it.
        std::error_code ec;
        const fs::path workingFolder = fs::current_path(ec);
        const std::wstring samples = (workingFolder / "assets" / "courses").wstring();

        OPENFILENAMEW dialog = {};
        dialog.lStructSize = sizeof(dialog);
        dialog.hwndOwner = GetActiveWindow();
        dialog.lpstrFilter = Filter;
        dialog.lpstrFile = file;
        dialog.nMaxFile = 4096;
        dialog.lpstrDefExt = L"fractal";
        dialog.Flags = OFN_EXPLORER | OFN_HIDEREADONLY | OFN_PATHMUSTEXIST;

        BOOL picked;
        if (save) {
            dialog.lpstrTitle = L"Export deck";
            dialog.Flags |= OFN_OVERWRITEPROMPT;
            picked = GetSaveFileNameW(&dialog);
        }
        else {
            dialog.lpstrTitle = L"Import a deck";
            dialog.lpstrInitialDir = samples.c_str();    // first time only, then the last used folder
            dialog.Flags |= OFN_FILEMUSTEXIST;
            picked = GetOpenFileNameW(&dialog);
        }

        fs::current_path(workingFolder, ec);
        if (picked)
            path = fs::path(file).u8string();
        return picked != 0;
    }
}

bool PickCourseFile(std::string& path) { return Run(false, L"", path); }

bool PickExportPath(const std::string& suggestedName, std::string& path) {
    return Run(true, fs::u8path(suggestedName).wstring(), path);
}

#else
// No dialog on other systems yet.
bool PickCourseFile(std::string&) { return false; }
bool PickExportPath(const std::string&, std::string&) { return false; }
#endif
