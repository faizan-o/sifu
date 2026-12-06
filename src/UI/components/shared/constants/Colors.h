/* Colors.h */
#pragma once

#include <imgui.h>
#include <string>

namespace Colors{
	inline constexpr ImVec4 PrimaryLightColor = ImVec4(
		11.0f / 255.0f,
		129.0f / 255.0f,
		115.0f / 255.0f,
		1.0f
	);

	inline constexpr ImVec4 PrimaryDarkColor = ImVec4(
		23.0f / 255.0f,
		59.0f / 255.0f,
		51.0f / 255.0f,
		1.0f
	);

	inline constexpr ImVec4 White = ImVec4(
		255.0f / 255.0f,
		255.0f / 255.0f,
		255.0f / 255.0f,
		1.0f
	);

	inline constexpr ImVec4 WindowBackground = ImVec4(
		246.0f / 255.0f,
		245.0f / 255.0f,
		239.0f / 255.0f,
		1.0f
	);

	inline constexpr ImVec4 Secondary = ImVec4(
		243.0f / 255.0f,
		162.0f / 255.0f,
		11.0f / 255.0f,
		1.0f
	);

	inline constexpr ImVec4 Gray = ImVec4(
		98.0f / 255.0f,
		115.0f / 255.0f,
		106.0f / 255.0f,
		1.0f
	);

	inline constexpr ImVec4 BorderColor = ImVec4(
		98.0f / 255.0f,
		115.0f / 255.0f,
		106.0f / 255.0f,
		0.2f
	);

	inline constexpr ImVec4 PrimaryLightBackground = ImVec4(
		228.0f / 255.0f,
		242.0f / 255.0f,
		236.0f / 255.0f,
		1.0f
	);

	// Neutral buttons (Save, Settings, + Add option) and ordering rows
	inline constexpr ImVec4 Neutral = ImVec4(
		240.0f / 255.0f,
		238.0f / 255.0f,
		230.0f / 255.0f,
		1.0f
	);

	inline constexpr ImVec4 FieldBorder = ImVec4(
		98.0f / 255.0f,
		115.0f / 255.0f,
		106.0f / 255.0f,
		0.25f
	);

	inline constexpr ImVec4 Danger = ImVec4(
		200.0f / 255.0f,
		60.0f / 255.0f,
		50.0f / 255.0f,
		1.0f
	);

	inline constexpr ImVec4 SecondaryLightBackground = ImVec4(
		253.0f / 255.0f,
		239.0f / 255.0f,
		200.0f / 255.0f,
		1.0f
	);

}

