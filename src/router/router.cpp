/* router.cpp */

#include "router.h"
#include "../ui/screens/OnBoardingScreen/OnBoardingScreen.h"
#include "../ui/screens/MyDecksScreen/MyDecksScreen.h"
#include "../ui/screens/LessonDesigner/LessonDesigner.h"
#include "../ui/screens/course_path/CoursePathScreen.h"
#include "../ui/screens/explore_decks/ExploreDecksScreen.h"
#include "../ui/screens/study_mode/StudyModeScreen.h"
#include "../ui/screens/lesson/LessonScreen.h"
#include "../ui/screens/progress/ProgressScreen.h"
#include "../ui/screens/user_details/UserDetailsScreen.h"
#include "../backend/storage/Profile.h"

namespace {
    // The onboarding is only for new students, see RenderScreen.
    Screen g_currentScreen = Screen::SCR_ONBOARDING;
}

void GoToRoute(Screen screen){
    g_currentScreen = screen;
}

Screen CurrentRoute(){
    return g_currentScreen;
}

void Router::RenderScreen(){
    // Who already gave a name starts on the dashboard.
    const bool welcome = g_currentScreen == Screen::SCR_ONBOARDING || g_currentScreen == Screen::SCR_USER_DETAILS;
    if (welcome && HasName())
        g_currentScreen = Screen::SCR_STUDY_MODE;

    // Every screen after the onboarding needs a name. The current route does not
    // change, so the screen that was asked for appears once there is a name.
    if (g_currentScreen != Screen::SCR_ONBOARDING && !HasName()) {
        UserDetailsScreen(this->_window);
        return;
    }

    // OnBoardingScreen and MyDecksScreen draw themselves when constructed.
    switch (g_currentScreen)
    {
    case Screen::SCR_LESSON_DESIGNER:
        LessonDesignScreen(this->_window);
        break;
    case Screen::SCR_DECK_LIBRARY:
        MyDecksScreen{ this->_window };
        break;
    case Screen::SCR_COURSE_PATH:
        CoursePathScreen(this->_window);
        break;
    case Screen::SCR_EXPLORE_DECKS:
        ExploreDecksScreen(this->_window);
        break;
    case Screen::SCR_STUDY_MODE:
        StudyModeScreen(this->_window);
        break;
    case Screen::SCR_LESSON:
        LessonScreen(this->_window);
        break;
    case Screen::SCR_PROGRESS:
        ProgressScreen(this->_window);
        break;
    case Screen::SCR_ONBOARDING:
    default:
        OnBoardingScreen{ this->_window };
        break;
    }
}
