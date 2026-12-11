/* Panel.cpp */
#include "Panel.h"
#include "../text/Text.h"

bool BeginPanel(const std::string& name, ImVec2 pos, ImVec2 size, ImVec4 background, bool scrollable, ImVec4 scrollbarColor)
{
    ImGui::SetNextWindowPos(pos);
    ImGui::SetNextWindowSize(size);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));      // we place everything ourselves
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 6.0f * TextScale());

    ImGui::PushStyleColor(ImGuiCol_WindowBg, background);
    ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, scrollbarColor);
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabHovered, ImVec4(scrollbarColor.x, scrollbarColor.y, scrollbarColor.z, scrollbarColor.w + 0.2f));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabActive, ImVec4(scrollbarColor.x, scrollbarColor.y, scrollbarColor.z, scrollbarColor.w + 0.3f));

    ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoBringToFrontOnFocus;

    if (!scrollable)
        flags |= ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

    return ImGui::Begin(name.c_str(), nullptr, flags);
}

void EndPanel()
{
    ImGui::End();
    ImGui::PopStyleColor(5);
    ImGui::PopStyleVar(5);
}
