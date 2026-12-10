/* PlotThumbnail.cpp */
#include "PlotThumbnail.h"
#include "../layout/Space.h"
#include "../constants/Colors.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace {
    // Height of the curve at position t (0 = left edge, 1 = right edge). Result is 0 - 1.
    float Curve(PlotKind kind, float t)
    {
        constexpr float kPi = 3.14159265f;
        switch (kind)
        {
        case PlotKind::Arch: return std::max(0.0f, 1.0f - 3.1f * (t - 0.55f) * (t - 0.55f));
        case PlotKind::Line: return 0.10f + 0.80f * t;
        case PlotKind::Wave: return 0.5f + 0.40f * sinf(2.0f * kPi * t * 1.05f + 0.5f);
        }
        return 0.0f;
    }

    // Where the orange dot sits
    float MarkerPosition(PlotKind kind)
    {
        return kind == PlotKind::Arch ? 0.58f : 0.68f;
    }

    ImU32 U32(const ImVec4& c) { return ImGui::ColorConvertFloat4ToU32(c); }
}

void PlotThumbnail(ImVec2 pos, ImVec2 size, PlotKind kind, PlotTint tint, float rounding, ImDrawFlags corners)
{
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 a = ToScreen(pos);
    const ImVec2 b(a.x + size.x, a.y + size.y);

    // background
    const ImVec4 bg = (tint == PlotTint::Green) ? Colors::ThumbGreen : Colors::ThumbYellow;
    dl->AddRectFilled(a, b, U32(bg), rounding, corners);

    // the area the chart is drawn in
    const float left = a.x + size.x * 0.12f;
    const float right = a.x + size.x * 0.95f;
    const float top = a.y + size.y * 0.20f;
    const float bottom = a.y + size.y * 0.80f;

    // faint grid
    const ImU32 gridCol = U32(Colors::WithAlpha(Colors::PrimaryLightColor, 0.22f));
    for (int i = 1; i <= 5; i++)
    {
        const float x = left + (right - left) * i / 6.0f;
        dl->AddLine(ImVec2(x, top), ImVec2(x, bottom), gridCol, 1.0f);
    }
    for (int i = 1; i <= 3; i++)
    {
        const float y = top + (bottom - top) * i / 4.0f;
        dl->AddLine(ImVec2(left, y), ImVec2(right, y), gridCol, 1.0f);
    }

    // axes
    const ImU32 axisCol = U32(Colors::WithAlpha(Colors::PrimaryDarkColor, 0.9f));
    const float axisThick = std::max(1.0f, size.y * 0.02f);
    dl->AddLine(ImVec2(left, top - size.y * 0.04f), ImVec2(left, bottom), axisCol, axisThick);
    dl->AddLine(ImVec2(left, bottom), ImVec2(right, bottom), axisCol, axisThick);

    // curve
    constexpr int kPoints = 40;
    std::vector<ImVec2> pts;
    pts.reserve(kPoints);
    for (int i = 0; i < kPoints; i++)
    {
        const float t = static_cast<float>(i) / (kPoints - 1);
        pts.push_back(ImVec2(left + (right - left) * t, bottom - Curve(kind, t) * (bottom - top)));
    }
    dl->AddPolyline(pts.data(), kPoints, U32(Colors::PrimaryLightColor), 0, std::max(1.5f, size.y * 0.035f));

    // orange marker: a dot with a short line through it
    const float tm = MarkerPosition(kind);
    const ImVec2 dot(left + (right - left) * tm, bottom - Curve(kind, tm) * (bottom - top));
    dl->AddLine(ImVec2(dot.x - size.x * 0.04f, dot.y), ImVec2(dot.x + size.x * 0.11f, dot.y), U32(Colors::Secondary), std::max(1.5f, size.y * 0.028f));
    dl->AddCircleFilled(dot, std::max(2.0f, size.y * 0.05f), U32(Colors::Secondary));
}
