#pragma once

#include <string>
#include <cstdint>
#include <cstddef>
#include <imgui.h>

using std::string;

class Image {
public:
	struct Texture
	{
		unsigned int id = 0;
		int width = 0;
		int height = 0;
		int channels = 0;
	};

	static bool DrawImage(const std::string&, ImVec2, ImVec2 = ImVec2(0.0f, 0.0f), ImVec2 = ImVec2(0.0f, 0.0f));

	static void UnloadImage(const std::string&);
	static void ClearCache();

	static size_t GetCachedImageCount();

	static Texture* LoadTexture(const std::string&);

	// For images that are not files. Afterwards DrawImage draws them by this key.
	static const Texture* LoadTextureFromMemory(const std::string& key, const std::string& bytes);
	static const Texture* FindTexture(const std::string& key);   // nullptr when not loaded
};


