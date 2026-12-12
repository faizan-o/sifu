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

	// ---- Lesson Designer ----

	// Mint wash: selected cards, soft buttons, correct answers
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

	// Delete actions
	inline constexpr ImVec4 Danger = ImVec4(
		200.0f / 255.0f,
		60.0f / 255.0f,
		50.0f / 255.0f,
		1.0f
	);

	// Warm wash behind the card-type picker icons
	inline constexpr ImVec4 SecondaryLightBackground = ImVec4(
		253.0f / 255.0f,
		239.0f / 255.0f,
		200.0f / 255.0f,
		1.0f
	);

	// Outline of text fields
	inline constexpr ImVec4 FieldBorder = ImVec4(
		98.0f / 255.0f,
		115.0f / 255.0f,
		106.0f / 255.0f,
		0.2f
	);
}
