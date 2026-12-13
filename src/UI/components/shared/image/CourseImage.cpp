/* CourseImage.cpp */

#include "CourseImage.h"
#include "Image.h"
#include "../../../../backend/storage/CourseImages.h"

#include <cstdint>
#include <filesystem>
#include <set>

using std::string;
using std::vector;

namespace {
    // Two courses can both have a "ramp.png", so the name alone is not enough to
    // find a loaded texture again. A few thousand letters tell images apart, and
    // are quick enough to look at in every frame.
    string TextureKey(const TAsset& asset) {
        const string& data = *asset.data;
        const size_t step = data.size() / 4096 + 1;
        uint64_t hash = 14695981039346656037ull;                  // FNV-1a
        for (size_t i = 0; i < data.size(); i += step) {
            hash ^= (unsigned char)data[i];
            hash *= 1099511628211ull;
        }
        return "course image " + asset.path + " " + std::to_string(data.size()) + " " + std::to_string(hash);
    }

    // Loads the image when needed. `key` is what Image::DrawImage wants.
    const Image::Texture* Load(const vector<TAsset>& assets, const string& name, string& key) {
        static std::set<string> unreadable;       // do not try these again in every frame

        const TAsset* asset = FindImage(assets, name);
        if (!asset)
            return nullptr;

        key = asset->data ? TextureKey(*asset) : asset->resolvedPath;
        if (unreadable.count(key))
            return nullptr;

        const Image::Texture* texture = nullptr;
        if (asset->data) {
            texture = Image::FindTexture(key);
            string bytes;
            if (!texture && DecodeImage(*asset->data, bytes))
                texture = Image::LoadTextureFromMemory(key, bytes);
        }
        else {
            // A course from before images were stored in the file.
            std::error_code ec;
            if (std::filesystem::exists(std::filesystem::u8path(key), ec))
                texture = Image::LoadTexture(key);
        }
        if (!texture)
            unreadable.insert(key);
        return texture;
    }
}

bool CourseImageSize(const vector<TAsset>& assets, const string& name, ImVec2& size) {
    string key;
    const Image::Texture* texture = Load(assets, name, key);
    if (!texture)
        return false;
    size = ImVec2((float)texture->width, (float)texture->height);
    return true;
}

bool DrawCourseImage(const vector<TAsset>& assets, const string& name, ImVec2 area) {
    string key;
    return Load(assets, name, key) && Image::DrawImage(key, area, ImVec2(0.02f, 0.02f), ImVec2(0.04f, 0.04f));
}
