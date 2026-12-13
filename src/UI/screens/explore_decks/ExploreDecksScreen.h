#pragma once

#include <string>

struct GLFWwindow;
void ExploreDecksScreen(GLFWwindow* window);

// Shows the courses that match `text`, the next time Explore is drawn.
// The other filters are cleared.
void SearchInExplore(const std::string& text);
