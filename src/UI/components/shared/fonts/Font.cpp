/* Font.cpp */

#include <imgui.h>
#include "Font.h"

#include <filesystem>

namespace Font {

	ImFont* Bold = nullptr;
	ImFont* Medium = nullptr;
	ImFont* Regular = nullptr;
	ImFont* Code = nullptr;

	void Initialize() {
		ImGuiIO& io = ImGui::GetIO();

		Regular = io.Fonts->AddFontFromFileTTF("assets/font/Inter_Regular.ttf", 18.0f);
		Medium = io.Fonts->AddFontFromFileTTF("assets/font/Inter_Medium.ttf", 18.0f);
		Bold = io.Fonts->AddFontFromFileTTF("assets/font/Inter_Bold.ttf", 18.0f);

		// Comes with Windows
		const char* const consolas = "C:/Windows/Fonts/consola.ttf";
		std::error_code ec;
		Code = std::filesystem::exists(consolas, ec) ? io.Fonts->AddFontFromFileTTF(consolas, 18.0f) : Regular;
	}
}
