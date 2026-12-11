/* PlotThumbnail.h */
#pragma once

#include <imgui.h>

enum class PlotKind { Arch, Line, Wave };     // which curve is drawn
enum class PlotTint { Green, Yellow };        // color of the background

// A small decorative chart (axes + grid + curve + orange marker) drawn inside a tinted rectangle.
// `pos` is window-local (top-left). `corners` says which corners of the rectangle are rounded
// (e.g. ImDrawFlags_RoundCornersTop for the top of a card).
void PlotThumbnail(ImVec2 pos, ImVec2 size, PlotKind kind, PlotTint tint, float rounding, ImDrawFlags corners = ImDrawFlags_RoundCornersAll);
