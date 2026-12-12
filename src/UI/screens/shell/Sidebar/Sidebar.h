/* Sidebar.h */
#pragma once

#include <GLFW/glfw3.h>

// The pages listed in the sidebar menu.
enum class SidebarItem {
    Dashboard,
    MyDecks,
    Explore,
    DesignMode,
    StudyMode,
    Progress,
    Settings
};

// true when the window is narrow: the sidebar then shows icons only.
bool SidebarIsCompact(GLFWwindow* window);

// Width of the sidebar in real pixels (the content window starts right after it).
float SidebarWidth(GLFWwindow* window);

// Draws the sidebar as its own window on the left. `active` is highlighted.
void Sidebar(GLFWwindow* window, SidebarItem active);
