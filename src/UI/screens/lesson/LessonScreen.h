/* LessonScreen.h */
#pragma once

#include <string>
#include <vector>

#include "../../../types/types.h"

struct GLFWwindow;
void LessonScreen(GLFWwindow* window);

// Choose what LessonScreen shows. "Save & exit" goes back to the screen that was
// current when these were called.
void ShowLessonIntro(const std::string& courseId, const std::string& deckId);
void ShowLessonCards(const std::string& courseId, const std::string& deckId);   // where the student stopped

// Shows a deck from the designer as students will see it, starting at card
// `index`. Works on a copy and records nothing. `images` are those of its course.
void ShowLessonPreview(const TDeck& deck, const std::vector<TAsset>& images, int index);
