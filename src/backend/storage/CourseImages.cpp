/* CourseImages.cpp */

#include "CourseImages.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>

using std::string;
using std::vector;
namespace fs = std::filesystem;

namespace {
    const char* const Alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    // Base64: every 3 bytes become 4 letters, "=" fills up the last group.
    string Encode(const string& bytes) {
        string out;
        out.reserve((bytes.size() + 2) / 3 * 4);
        for (size_t i = 0; i < bytes.size(); i += 3) {
            const size_t left = bytes.size() - i;
            uint32_t group = (uint32_t)(unsigned char)bytes[i] << 16;
            if (left > 1) group |= (uint32_t)(unsigned char)bytes[i + 1] << 8;
            if (left > 2) group |= (uint32_t)(unsigned char)bytes[i + 2];
            out += Alphabet[(group >> 18) & 63];
            out += Alphabet[(group >> 12) & 63];
            out += left > 1 ? Alphabet[(group >> 6) & 63] : '=';
            out += left > 2 ? Alphabet[group & 63] : '=';
        }
        return out;
    }

    // Looks at the first bytes, because a file can have any extension.
    bool IsImageFile(const string& bytes) {
        const auto starts = [&bytes](const string& magic) { return bytes.compare(0, magic.size(), magic) == 0; };
        return starts("\x89PNG") || starts("\xFF\xD8\xFF") || starts("GIF8") || starts("BM");
    }

    bool ReadImage(const fs::path& file, string& data, string& error) {
        std::error_code ec;
        const auto size = fs::file_size(file, ec);
        if (ec) {
            error = "The file could not be opened.";
            return false;
        }
        if (size > (uintmax_t)MaxImageMegabytes * 1024 * 1024) {
            error = "It is larger than " + std::to_string(MaxImageMegabytes) + " MB. Make it smaller and try again.";
            return false;
        }
        std::ifstream in(file, std::ios::binary);
        const string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        if (!in || bytes.empty()) {
            error = "The file could not be read.";
            return false;
        }
        if (!IsImageFile(bytes)) {
            error = "Only PNG, JPG, BMP and GIF images can be used.";
            return false;
        }
        data = Encode(bytes);
        return true;
    }

    // "ramp.png", or "ramp-2.png" when the course has another image called that.
    string FreeName(const TCourse& course, const fs::path& file) {
        const string stem = file.stem().u8string();
        const string extension = file.extension().u8string();
        string name = stem + extension;
        for (int n = 2; FindImage(course.assets, name); n++)
            name = stem + "-" + std::to_string(n) + extension;
        return name;
    }
}

const TAsset* FindImage(const vector<TAsset>& assets, const string& name) {
    for (const TAsset& asset : assets)
        if (asset.path == name)
            return &asset;
    return nullptr;
}

bool AddImage(TCourse& course, const string& file, string& name, string& error) {
    const fs::path path = fs::u8path(file);
    string data;
    if (!ReadImage(path, data, error))
        return false;

    for (const TAsset& asset : course.assets) {
        if (asset.data && *asset.data == data) {
            name = asset.path;
            return true;
        }
    }

    TAsset asset;
    asset.path = FreeName(course, path);
    asset.data = std::make_shared<const string>(std::move(data));
    name = asset.path;
    course.assets.push_back(asset);
    return true;
}

int EmbedImages(TCourse& course) {
    int added = 0;
    for (size_t i = 0; i < course.assets.size(); i++) {
        if (course.assets[i].data)
            continue;

        // Paths typed in older versions are relative to the program, not to the course.
        const string oldName = course.assets[i].path;
        std::error_code ec;
        fs::path file = fs::u8path(course.assets[i].resolvedPath);
        if (!fs::exists(file, ec))
            file = fs::current_path(ec) / fs::u8path(oldName);

        string data, error;
        if (!ReadImage(file, data, error))
            continue;

        // Only the file name is kept: the rest of the path means nothing elsewhere.
        const string name = FreeName(course, file);
        course.assets[i].path = name;
        course.assets[i].resolvedPath.clear();
        course.assets[i].data = std::make_shared<const string>(std::move(data));
        for (TModule& module : course.modules)
            for (TDeck& deck : module.decks)
                for (TCard& card : deck.cards)
                    if (card.imagePath == oldName)
                        card.imagePath = name;
        added++;
    }
    return added;
}

bool DecodeImage(const string& data, string& bytes) {
    signed char value[256];
    for (signed char& v : value)
        v = -1;
    for (int i = 0; i < 64; i++)
        value[(unsigned char)Alphabet[i]] = (signed char)i;

    bytes.clear();
    bytes.reserve(data.size() / 4 * 3);
    uint32_t group = 0;
    int bits = 0;
    for (char c : data) {
        if (c == '=')
            break;
        const int v = value[(unsigned char)c];
        if (v < 0)
            return false;
        group = (group << 6) | (uint32_t)v;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            bytes += (char)((group >> bits) & 255);
        }
    }
    return !bytes.empty();
}
