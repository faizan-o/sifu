/* router.h */

#pragma once

struct GLFWwindow;

enum class Screen{
    SCR_ONBOARDING,
    SCR_LESSON_DESIGNER,
    SCR_USER_DETAILS,       // asks for the name, see Router::RenderScreen
    SCR_DECK_LIBRARY,       // "My courses" (MyDecksScreen)
    SCR_EXPLORE_DECKS,
    SCR_STUDY_MODE,
    SCR_LESSON,             // a lesson: introduction, cards, result
    SCR_PROGRESS,
    SCR_COURSE_PATH,        // an imported course: its modules and decks, some locked
};

// Switch to another screen. Safe to call from any button: the new screen
// is drawn from the next frame, so the current one finishes drawing first.
void GoToRoute(Screen screen);

// The screen that is shown right now.
Screen CurrentRoute();

class Router{

private:
    GLFWwindow* _window;

public:
    Router(GLFWwindow* window): _window(window){};

    // Draws whichever screen is current. Called once per frame.
    void RenderScreen();

};
