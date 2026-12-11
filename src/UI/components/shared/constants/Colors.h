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

		// ---- Added for the app shell / My Decks screen ----
		// Same color, different transparency.
		inline constexpr ImVec4 WithAlpha(const ImVec4& c, float a) { return ImVec4(c.x, c.y, c.z, a); }

		// Pale backgrounds behind the deck thumbnails
		inline constexpr ImVec4 ThumbGreen = ImVec4(
			224.0f / 255.0f,
			238.0f / 255.0f,
			230.0f / 255.0f,
			1.0f
		);

		inline constexpr ImVec4 ThumbYellow = ImVec4(
			253.0f / 255.0f,
			241.0f / 255.0f,
			208.0f / 255.0f,
			1.0f
		);

}
