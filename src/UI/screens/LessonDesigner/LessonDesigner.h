/* LessonDesigner.h */
#pragma once

#include "../../../types/types.h"

struct GLFWwindow;

// Entry point: draws the whole lesson designer for the current frame.
void LessonDesignScreen(GLFWwindow* window);

// Main area screens
void CardTypePickerScreen();
void McqDesignerScreen(TCard& card);
void EnsureOneCorrectAnswer(TCard& card);
void OrderingDesignerScreen(TCard& card);
void TextDesignerScreen(TCard& card);

// Right hand properties panel
void PropertiesPanel(TCard& card);

// Helpers shared by the main area screens
void DesignerPageTitle(const string& title);
void BeginScrollArea(float footerHeight);
void EndScrollArea();
float DesignerFooterHeight();
void DesignerFooter(const char* previewLabel);
