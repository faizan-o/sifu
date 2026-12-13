/* GridBoard.cpp */

#include "GridBoard.h"

#include <cmath>

namespace {
    const ImU32 Dark = IM_COL32(38, 50, 56, 255);
    const ImU32 White = IM_COL32(255, 255, 255, 255);

    // Draws in a square that goes from -1 to 1.
    struct Pen {
        ImDrawList* dl;
        ImVec2 center;
        float r;

        ImVec2 P(float x, float y) const { return ImVec2(center.x + x * r, center.y + y * r); }
        void Circle(float x, float y, float radius, ImU32 color) const { dl->AddCircleFilled(P(x, y), radius * r, color); }
        void Triangle(ImVec2 a, ImVec2 b, ImVec2 c, ImU32 color) const { dl->AddTriangleFilled(P(a.x, a.y), P(b.x, b.y), P(c.x, c.y), color); }
        void Rect(float x1, float y1, float x2, float y2, float round, ImU32 color) const { dl->AddRectFilled(P(x1, y1), P(x2, y2), color, round * r); }
        void Smile(float x, float y, float radius, ImU32 color) const {
            dl->PathArcTo(P(x, y), radius * r, 0.35f, 2.79f);
            dl->PathStroke(color, 0, 0.09f * r);
        }
        void Eye(float x, float y, float radius) const {
            Circle(x, y, radius, Dark);
            Circle(x + radius * 0.35f, y - radius * 0.35f, radius * 0.35f, White);
        }
    };

    void Fox(const Pen& pen) {
        const ImU32 orange = IM_COL32(232, 124, 62, 255), inner = IM_COL32(120, 62, 40, 255), cream = IM_COL32(255, 240, 222, 255);
        pen.Triangle({ -0.86f, -0.95f }, { -0.82f, 0.05f }, { -0.08f, -0.45f }, orange);
        pen.Triangle({ 0.86f, -0.95f }, { 0.82f, 0.05f }, { 0.08f, -0.45f }, orange);
        pen.Triangle({ -0.74f, -0.70f }, { -0.70f, -0.20f }, { -0.36f, -0.42f }, inner);
        pen.Triangle({ 0.74f, -0.70f }, { 0.70f, -0.20f }, { 0.36f, -0.42f }, inner);
        pen.Circle(0.0f, 0.12f, 0.80f, orange);
        pen.Circle(-0.30f, 0.42f, 0.40f, cream);
        pen.Circle(0.30f, 0.42f, 0.40f, cream);
        pen.Eye(-0.34f, 0.02f, 0.14f);
        pen.Eye(0.34f, 0.02f, 0.14f);
        pen.Circle(0.0f, 0.34f, 0.12f, Dark);
        pen.Smile(0.0f, 0.46f, 0.18f, Dark);
    }

    void Robot(const Pen& pen) {
        const ImU32 blue = IM_COL32(86, 125, 190, 255), deep = IM_COL32(58, 88, 140, 255), light = IM_COL32(126, 232, 214, 255);
        pen.Rect(-0.05f, -0.80f, 0.05f, -0.45f, 0.0f, deep);
        pen.Circle(0.0f, -0.82f, 0.14f, IM_COL32(244, 180, 64, 255));
        pen.Rect(-0.98f, -0.12f, -0.70f, 0.38f, 0.10f, deep);
        pen.Rect(0.70f, -0.12f, 0.98f, 0.38f, 0.10f, deep);
        pen.Rect(-0.82f, -0.52f, 0.82f, 0.82f, 0.30f, blue);
        pen.Rect(-0.60f, -0.30f, 0.60f, 0.56f, 0.20f, Dark);
        pen.Rect(-0.38f, -0.14f, -0.16f, 0.16f, 0.10f, light);
        pen.Rect(0.16f, -0.14f, 0.38f, 0.16f, 0.10f, light);
        pen.Smile(0.0f, 0.20f, 0.20f, light);
    }

    void Frog(const Pen& pen) {
        const ImU32 green = IM_COL32(140, 184, 72, 255), belly = IM_COL32(206, 226, 150, 255), cheek = IM_COL32(240, 150, 140, 255);
        pen.Circle(-0.44f, -0.46f, 0.34f, green);
        pen.Circle(0.44f, -0.46f, 0.34f, green);
        pen.Rect(-0.92f, -0.46f, 0.92f, 0.82f, 0.60f, green);
        pen.Rect(-0.56f, 0.34f, 0.56f, 0.82f, 0.24f, belly);
        pen.Circle(-0.44f, -0.48f, 0.24f, White);
        pen.Circle(0.44f, -0.48f, 0.24f, White);
        pen.Eye(-0.42f, -0.46f, 0.15f);
        pen.Eye(0.42f, -0.46f, 0.15f);
        pen.Circle(-0.66f, 0.10f, 0.12f, cheek);
        pen.Circle(0.66f, 0.10f, 0.12f, cheek);
        pen.Smile(0.0f, -0.04f, 0.36f, Dark);
    }
}

void DrawGem(ImDrawList* dl, ImVec2 center, float size) {
    const Pen pen{ dl, center, size * 0.5f };
    pen.Triangle({ -0.90f, -0.20f }, { -0.45f, -0.75f }, { -0.30f, -0.20f }, IM_COL32(186, 150, 236, 255));
    pen.Triangle({ -0.45f, -0.75f }, { 0.45f, -0.75f }, { -0.30f, -0.20f }, IM_COL32(222, 202, 252, 255));
    pen.Triangle({ 0.45f, -0.75f }, { 0.30f, -0.20f }, { -0.30f, -0.20f }, IM_COL32(206, 178, 246, 255));
    pen.Triangle({ 0.45f, -0.75f }, { 0.90f, -0.20f }, { 0.30f, -0.20f }, IM_COL32(164, 124, 224, 255));
    pen.Triangle({ -0.90f, -0.20f }, { -0.30f, -0.20f }, { 0.0f, 0.85f }, IM_COL32(152, 110, 216, 255));
    pen.Triangle({ -0.30f, -0.20f }, { 0.30f, -0.20f }, { 0.0f, 0.85f }, IM_COL32(176, 138, 234, 255));
    pen.Triangle({ 0.30f, -0.20f }, { 0.90f, -0.20f }, { 0.0f, 0.85f }, IM_COL32(128, 88, 194, 255));
}

void DrawDashedRect(ImDrawList* dl, ImVec2 min, ImVec2 max, ImU32 color, float thickness, float dash) {
    for (float x = min.x; x < max.x; x += dash * 2.0f) {
        const float end = x + dash < max.x ? x + dash : max.x;
        dl->AddLine(ImVec2(x, min.y), ImVec2(end, min.y), color, thickness);
        dl->AddLine(ImVec2(x, max.y), ImVec2(end, max.y), color, thickness);
    }
    for (float y = min.y; y < max.y; y += dash * 2.0f) {
        const float end = y + dash < max.y ? y + dash : max.y;
        dl->AddLine(ImVec2(min.x, y), ImVec2(min.x, end), color, thickness);
        dl->AddLine(ImVec2(max.x, y), ImVec2(max.x, end), color, thickness);
    }
}

void DrawGridField(ImDrawList* dl, ImVec2 min, ImVec2 max, ImVec2 board, float cell, float rounding, ImDrawFlags corners) {
    dl->AddRectFilled(min, max, IM_COL32(17, 43, 44, 255), rounding, corners);
    const ImU32 line = IM_COL32(120, 190, 175, 26);
    for (float x = board.x - cell * (float)(int)((board.x - min.x) / cell); x < max.x; x += cell)
        dl->AddLine(ImVec2(x, min.y), ImVec2(x, max.y), line);
    for (float y = board.y - cell * (float)(int)((board.y - min.y) / cell); y < max.y; y += cell)
        dl->AddLine(ImVec2(min.x, y), ImVec2(max.x, y), line);
}

void DrawGridBoard(ImDrawList* dl, const TCard& card, ImVec2 min, float cell, unsigned collected) {
    const ImVec2 max(min.x + cell * card.gridColumns, min.y + cell * card.gridRows);
    const float edge = cell * 0.09f, round = cell * 0.2f;
    dl->AddRectFilled(ImVec2(min.x - edge, min.y - edge), ImVec2(max.x + edge, max.y + edge), IM_COL32(150, 214, 198, 255), round + edge);
    dl->AddRectFilled(min, max, IM_COL32(30, 84, 80, 255), round);
    const ImU32 line = IM_COL32(112, 178, 164, 150);
    for (int x = 1; x < card.gridColumns; x++)
        dl->AddLine(ImVec2(min.x + x * cell, min.y), ImVec2(min.x + x * cell, max.y), line);
    for (int y = 1; y < card.gridRows; y++)
        dl->AddLine(ImVec2(min.x, min.y + y * cell), ImVec2(max.x, min.y + y * cell), line);
    for (size_t i = 0; i < card.gems.size(); i++)
        if (!(collected & (1u << i)))
            DrawGem(dl, ImVec2(min.x + (card.gems[i].x + 0.5f) * cell, min.y + (card.gems[i].y + 0.5f) * cell), cell * 0.56f);
}

void DrawGridCharacter(ImDrawList* dl, int character, ImVec2 center, float size) {
    const Pen pen{ dl, center, size * 0.5f };
    if (character == 1)      Robot(pen);
    else if (character == 2) Frog(pen);
    else                     Fox(pen);
}

void DrawGridFacing(ImDrawList* dl, ImVec2 center, float cell, float facing) {
    const float angle = facing * 1.5707963f;                  // clockwise, 0 = right
    const ImVec2 d(std::cos(angle), std::sin(angle)), side(-d.y, d.x);
    const float tip = cell * 0.47f, base = cell * 0.33f, half = cell * 0.13f;
    dl->AddTriangleFilled(ImVec2(center.x + d.x * tip, center.y + d.y * tip),
        ImVec2(center.x + d.x * base + side.x * half, center.y + d.y * base + side.y * half),
        ImVec2(center.x + d.x * base - side.x * half, center.y + d.y * base - side.y * half), IM_COL32(255, 206, 92, 255));
}
