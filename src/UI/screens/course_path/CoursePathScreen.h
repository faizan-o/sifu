/* CoursePathScreen.h
 *
 * An imported course as a path: its modules from top to bottom, with their decks
 * on it. A deck is locked until the ones before it were finished.
 */
#pragma once

#include <string>

struct GLFWwindow;

// Chooses the course (in decks/study). Follow with GoToRoute(Screen::SCR_COURSE_PATH).
void ShowCoursePath(const std::string& courseId);

void CoursePathScreen(GLFWwindow* window);
