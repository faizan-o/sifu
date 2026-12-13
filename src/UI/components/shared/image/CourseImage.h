/* CourseImage.h
 *
 * Draws the images that are stored in a course.
 */
#pragma once

#include <imgui.h>
#include <string>
#include <vector>

#include "../../../../types/types.h"

// Size in pixels. False when there is no such image or it cannot be read.
bool CourseImageSize(const std::vector<TAsset>& assets, const std::string& name, ImVec2& size);

// Draws the image at the cursor, as large as fits in `area`, centred. Draws
// nothing and returns false when it cannot be read.
bool DrawCourseImage(const std::vector<TAsset>& assets, const std::string& name, ImVec2 area);
