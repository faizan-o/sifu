/* FileDialog.h
 *
 * The Windows "Open" and "Save as" dialogs. They wait until
 * the user is done and return false when it was cancelled. Paths are UTF-8.
 */
#pragma once

#include <string>

bool PickCourseFile(std::string& path);
bool PickImageFile(std::string& path);
bool PickExportPath(const std::string& suggestedName, std::string& path);
