/* LessonDesignLayout.cpp */

#include "LessonDesignLayout.h"
#include "../lesson-design-sidebar/LessonDesignSidebar.h"
#include "../lesson-design-header/LessonDesignHeader.h"
#include "../designer-widgets/DesignerWidgets.h"
#include "../../../screens/BasicScreen.h"
#include "../../shared/constants/Colors.h"

#include <algorithm>
#include <imgui.h>

using namespace UI;

namespace {

    enum Edge { EdgeNone, EdgeBottom, EdgeRight, EdgeLeft };

    void BeginRegion(const char* id, ImVec2 pos, ImVec2 size, const ImVec4& bg, ImVec2 padding, Edge border) {
        ImGui::SetCursorPos(pos);

        ImGui::PushStyleColor(ImGuiCol_ChildBg, bg);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, padding);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0.0f);

        ImGui::BeginChild(id, size, ImGuiChildFlags_AlwaysUseWindowPadding,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        ImGui::PopStyleVar(3);
        ImGui::PopStyleColor();

        // 1px separator on one edge of the region
        const ImVec2 min = ImGui::GetWindowPos();
        const ImVec2 max(min.x + size.x, min.y + size.y);
        const ImU32 color = ImGui::ColorConvertFloat4ToU32(Colors::BorderColor);
        ImDrawList* dl = ImGui::GetWindowDrawList();

        switch (border) {
        case EdgeBottom: dl->AddLine(ImVec2(min.x, max.y - 1.0f), ImVec2(max.x, max.y - 1.0f), color); break;
        case EdgeRight:  dl->AddLine(ImVec2(max.x - 1.0f, min.y), ImVec2(max.x - 1.0f, max.y), color); break;
        case EdgeLeft:   dl->AddLine(ImVec2(min.x, min.y), ImVec2(min.x, max.y), color); break;
        default: break;
        }
    }

    void EndRegion() { ImGui::EndChild(); }
}

void LessonDesignLayout(GLFWwindow* window, void (*mainContent)(), void (*properties)()) {
    BasicScreen("Lesson Design", window);

    // Light scrollbars for the light theme
    ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, WithAlpha(Colors::Gray, 0.25f));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabHovered, WithAlpha(Colors::Gray, 0.40f));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabActive, WithAlpha(Colors::Gray, 0.55f));
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, S(8.0f));

    const ImVec2 screen = ImGui::GetContentRegionAvail();

    const float headerH = S(62.0f);
    const float bodyH = screen.y - headerH;
    const float sidebarW = std::max(screen.x * 0.18f, 210.0f);
    const float propertiesW = properties ? std::max(screen.x * 0.20f, 230.0f) : 0.0f;
    const float mainW = screen.x - sidebarW - propertiesW;

    // Header
    BeginRegion("##header", ImVec2(0, 0), ImVec2(screen.x, headerH), Colors::White, ImVec2(0, 0), EdgeBottom);
    LessonDesignHeader(ImVec2(screen.x, headerH), sidebarW * 0.92f);
    EndRegion();

    // Sidebar
    BeginRegion("##sidebar", ImVec2(0, headerH), ImVec2(sidebarW, bodyH), Colors::White, ImVec2(S(16.0f), S(18.0f)), EdgeRight);
    LessonDesignSidebar();
    EndRegion();

    // Main content
    BeginRegion("##main", ImVec2(sidebarW, headerH), ImVec2(mainW, bodyH), Colors::WindowBackground, ImVec2(S(28.0f), S(22.0f)), EdgeNone);
    if (mainContent)
        mainContent();
    EndRegion();

    // Properties
    if (properties) {
        BeginRegion("##properties", ImVec2(sidebarW + mainW, headerH), ImVec2(propertiesW, bodyH), Colors::White, ImVec2(S(20.0f), S(22.0f)), EdgeLeft);
        properties();
        EndRegion();
    }

    ImGui::PopStyleVar();
    ImGui::PopStyleColor(4);

    EndBasicScreen();
}
