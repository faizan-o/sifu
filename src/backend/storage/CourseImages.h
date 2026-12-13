/* CourseImages.h
 *
 * Images are kept inside the course file, as base64 text, so a course is one file
 * that works on any computer. Cards refer to an image by its name in the course.
 */
#pragma once

#include <string>
#include <vector>

#include "../../types/types.h"

inline constexpr int MaxImageMegabytes = 5;

// Reads a PNG, JPG, BMP or GIF file into the course and fills `name` with what the
// card has to refer to. The same picture is only stored once.
bool AddImage(TCourse& course, const std::string& file, std::string& name, std::string& error);

// Puts images that are still separate files into the course. Ones that cannot be
// read stay as they are. Returns how many were added.
int EmbedImages(TCourse& course);

// nullptr when the course has no image with this name.
const TAsset* FindImage(const std::vector<TAsset>& assets, const std::string& name);

// The image file itself, from TAsset::data. False when the text is damaged.
bool DecodeImage(const std::string& data, std::string& bytes);
