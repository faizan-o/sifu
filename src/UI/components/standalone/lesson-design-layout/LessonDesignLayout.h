/* LessonDesignLayout.h */
#pragma once

#include <imgui.h>

struct GLFWwindow;

// Full screen designer layout:
//   header (top) | sidebar (left) | main content | properties (right, optional)
// `mainContent` and `properties` are drawn inside their own child windows.
// Pass nullptr for `properties` to give the main area the full width.
void LessonDesignLayout(GLFWwindow* window, void (*mainContent)(), void (*properties)());
