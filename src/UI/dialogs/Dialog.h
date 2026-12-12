/* Dialog.h
 *
 * White pop-up dialogs. ShowNotice and ShowConfirm can be called from any
 * screen; RenderDialogs draws them on top of whatever screen is shown.
 */
#pragma once

#include <functional>
#include <string>

void ShowNotice(const std::string& title, const std::string& message);

// Two buttons: Cancel, and `action`, which runs `onConfirm`.
void ShowConfirm(const std::string& title, const std::string& message,
                 const std::string& action, std::function<void()> onConfirm);

// Called once per frame, after the current screen.
void RenderDialogs();

// For dialogs with their own content. Open with ImGui::OpenPopup(id), and call
// EndDialog() only when BeginDialog returned true.
bool BeginDialog(const char* id, const char* title);
void EndDialog();
