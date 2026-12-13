/* MyDecksScreen.h */
#pragma once

#include <GLFW/glfw3.h>

// The "My courses" page. Like OnBoardingScreen, constructing it draws it.
// It is made of two separate windows: the sidebar (left) and the content (right).
class MyDecksScreen {
public:
    MyDecksScreen(GLFWwindow*);
};
