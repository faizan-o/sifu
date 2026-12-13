/* Font.h */
#pragma once

#include <imgui.h>

namespace Font {
	extern ImFont* Regular;
	extern ImFont* Medium;
	extern ImFont* Bold;
	extern ImFont* Code;      // all letters equally wide

	void Initialize();

}