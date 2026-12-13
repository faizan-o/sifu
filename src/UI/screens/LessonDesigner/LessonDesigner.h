/* LessonDesigner.h */
#pragma once

#include "../../../types/types.h"

struct GLFWwindow;

// Entry point: draws the whole lesson designer for the current frame.
void LessonDesignScreen(GLFWwindow* window);

// Main area screens
void CourseSettingsScreen();
void ModuleSettingsScreen(TModule& module);
void DeckSettingsScreen(TDeck& deck);
void CardTypePickerScreen();
void McqDesignerScreen(TCard& card);
void EnsureOneCorrectAnswer(TCard& card);
void OrderingDesignerScreen(TCard& card);
void TextDesignerScreen(TCard& card);
void FillBlankDesignerScreen(TCard& card);
void GridDesignerScreen(TCard& card);
void TimeBombDesignerScreen(TCard& card);
void PredictDesignerScreen(TCard& card);
void CircuitDesignerScreen(TCard& card);

// The image of an explanation or a question: add, replace, remove
bool CardHasImage(const TCard& card);
void PickCardImage(TCard& card);
void CardImageField(TCard& card, const char* label);

// Right hand properties panel
void PropertiesPanel(TCard& card);

// Helpers shared by the main area screens
void DesignerPageTitle(const string& title);
void BeginScrollArea(float footerHeight);
void EndScrollArea();
float DesignerFooterHeight();
void DesignerFooter(const char* previewLabel);
