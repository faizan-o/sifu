/* FileDialog.cpp */

#include "FileDialog.h"

#include <filesystem>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>

namespace fs = std::filesystem;

namespace {
    enum class Pick { Course, Export, Image };

    const wchar_t* const ImageFilter = L"Images (*.png;*.jpg;*.jpeg;*.bmp;*.gif)\0*.png;*.jpg;*.jpeg;*.bmp;*.gif\0";
    const wchar_t* const Filter = L"Fractal course (*.fractal)\0*.fractal\0All files (*.*)\0*.*\0";

    bool Run(Pick pick, const std::wstring& name, std::string& path) {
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
        if (pick == Pick::Export) {
            dialog.lpstrTitle = L"Export course";
            dialog.Flags |= OFN_OVERWRITEPROMPT;
            picked = GetSaveFileNameW(&dialog);
        }
        else if (pick == Pick::Image) {
            dialog.lpstrTitle = L"Add an image";
            dialog.lpstrFilter = ImageFilter;
            dialog.lpstrDefExt = nullptr;
            dialog.Flags |= OFN_FILEMUSTEXIST;
            picked = GetOpenFileNameW(&dialog);
        }
        else {
            dialog.lpstrTitle = L"Import a course";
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

bool PickCourseFile(std::string& path) { return Run(Pick::Course, L"", path); }
bool PickImageFile(std::string& path) { return Run(Pick::Image, L"", path); }

bool PickExportPath(const std::string& suggestedName, std::string& path) {
    return Run(Pick::Export, fs::u8path(suggestedName).wstring(), path);
}

#else
// No dialog on other systems yet.
bool PickCourseFile(std::string&) { return false; }
bool PickImageFile(std::string&) { return false; }
bool PickExportPath(const std::string&, std::string&) { return false; }
#endif
