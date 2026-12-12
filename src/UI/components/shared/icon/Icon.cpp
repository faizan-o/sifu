/* Icon.cpp */
#include "Icon.h"
#include "../layout/Space.h"
#include <algorithm>
#include <cmath>

void Icon(IconType type, ImVec2 center, float size, ImVec4 color)
{
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 c = ToScreen(center);
    const ImU32 col = ImGui::ColorConvertFloat4ToU32(color);
    const float s = size;
    const float t = std::max(1.0f, s * 0.09f);       // line thickness

    // P(x, y): a point inside the icon box, with x and y between -0.5 and +0.5
    auto P = [&](float x, float y) { return ImVec2(c.x + x * s, c.y + y * s); };

    switch (type)
    {
    case IconType::Decks:       // card with text lines
        dl->AddRect(P(-0.45f, -0.45f), P(0.45f, 0.45f), col, s * 0.12f, 0, t);
        dl->AddLine(P(-0.45f, -0.12f), P(0.45f, -0.12f), col, t);
        dl->AddLine(P(-0.45f, 0.18f), P(0.45f, 0.18f), col, t);
        break;

    case IconType::Design:      // diamond
    {
        const ImVec2 pts[4] = { P(0.0f, -0.5f), P(0.5f, 0.0f), P(0.0f, 0.5f), P(-0.5f, 0.0f) };
        dl->AddPolyline(pts, 4, col, ImDrawFlags_Closed, t);
        break;
    }

    case IconType::Study:       // play triangle
        dl->AddTriangle(P(-0.3f, -0.45f), P(0.45f, 0.0f), P(-0.3f, 0.45f), col, t);
        break;

    case IconType::Dashboard:   // grid
        dl->AddRect(P(-0.42f, -0.42f), P(0.42f, 0.42f), col, s * 0.06f, 0, t);
        for (float line : { -0.14f, 0.14f })
        {
            dl->AddLine(P(line, -0.42f), P(line, 0.42f), col, t);
            dl->AddLine(P(-0.42f, line), P(0.42f, line), col, t);
        }
        break;

    case IconType::Explore:     // two rings
        dl->AddCircle(c, s * 0.46f, col, 0, t);
        dl->AddCircle(c, s * 0.24f, col, 0, t);
        break;

    case IconType::Progress:    // columns
        dl->AddRect(P(-0.42f, -0.42f), P(0.42f, 0.42f), col, s * 0.06f, 0, t);
        dl->AddLine(P(-0.14f, -0.42f), P(-0.14f, 0.42f), col, t);
        dl->AddLine(P(0.14f, -0.42f), P(0.14f, 0.42f), col, t);
        break;

    case IconType::Settings:    // gear: a ring with teeth
        dl->AddCircle(c, s * 0.32f, col, 0, t * 1.3f);
        dl->AddCircle(c, s * 0.12f, col, 0, t);
        for (int i = 0; i < 8; i++)
        {
            const float angle = 3.14159265f * 0.25f * i;
            const float x = cosf(angle), y = sinf(angle);
            dl->AddLine(P(x * 0.34f, y * 0.34f), P(x * 0.49f, y * 0.49f), col, t * 1.8f);
        }
        break;

    case IconType::Search:      // magnifying glass
        dl->AddCircle(P(-0.08f, -0.08f), s * 0.32f, col, 0, t * 1.2f);
        dl->AddLine(P(0.16f, 0.16f), P(0.44f, 0.44f), col, t * 1.4f);
        break;

    case IconType::ChevronLeft:
    {
        const ImVec2 pts[3] = { P(0.15f, -0.3f), P(-0.15f, 0.0f), P(0.15f, 0.3f) };
        dl->AddPolyline(pts, 3, col, 0, t * 1.2f);
        break;
    }
    case IconType::ChevronRight:
    {
        const ImVec2 pts[3] = { P(-0.15f, -0.3f), P(0.15f, 0.0f), P(-0.15f, 0.3f) };
        dl->AddPolyline(pts, 3, col, 0, t * 1.2f);
        break;
    }
    }
}
