/* Dialog.cpp */

#include "Dialog.h"
#include "../components/shared/constants/Colors.h"
#include "../components/shared/fonts/Font.h"
#include "../components/standalone/designer-widgets/DesignerWidgets.h"

#include <imgui.h>

using namespace UI;

namespace {
    const char* const PopupId = "##app_dialog";

    struct Request {
        bool open = false;
        std::string title;
        std::string message;
        std::string action;                  // empty: a notice with just OK
        std::function<void()> onConfirm;
    };
    Request g_Request;
}

void ShowNotice(const std::string& title, const std::string& message) {
    g_Request = { true, title, message, "", nullptr };
}

void ShowConfirm(const std::string& title, const std::string& message,
                 const std::string& action, std::function<void()> onConfirm) {
    g_Request = { true, title, message, action, std::move(onConfirm) };
}

void RenderDialogs() {
    if (g_Request.open) {
        g_Request.open = false;
        ImGui::OpenPopup(PopupId);
    }

    if (!BeginDialog(PopupId, g_Request.title.c_str()))
        return;

    UI::Text(g_Request.message, 13.0f, Font::Regular, Colors::Gray, true);
    Gap(16.0f);

    const float width = ImGui::GetContentRegionAvail().x;
    const float height = S(36.0f);
    std::function<void()> confirmed;

    if (g_Request.action.empty()) {
        if (FlatButton("OK", ImVec2(width, height), ButtonKind::Primary))
            ImGui::CloseCurrentPopup();
    }
    else {
        const float gap = S(10.0f);
        const float half = (width - gap) * 0.5f;
        if (FlatButton("Cancel", ImVec2(half, height), ButtonKind::Neutral))
            ImGui::CloseCurrentPopup();
        ImGui::SameLine(0.0f, gap);
        if (FlatButton(g_Request.action.c_str(), ImVec2(half, height), ButtonKind::Primary)) {
            confirmed = g_Request.onConfirm;
            ImGui::CloseCurrentPopup();
        }
    }
    EndDialog();

    if (confirmed)
        confirmed();     // last, because it may show the next dialog
}

bool BeginDialog(const char* id, const char* title) {
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(S(440.0f), 0.0f));

    ImGui::PushStyleColor(ImGuiCol_PopupBg, Colors::White);
    ImGui::PushStyleColor(ImGuiCol_Border, Colors::BorderColor);
    ImGui::PushStyleColor(ImGuiCol_ModalWindowDimBg, UI::WithAlpha(Colors::PrimaryDarkColor, 0.35f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(S(26.0f), S(24.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, S(12.0f));

    const bool open = ImGui::BeginPopupModal(id, nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);

    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(3);

    if (open) {
        UI::Text(title, 18.0f, Font::Bold, Colors::PrimaryDarkColor, true);
        Gap(12.0f);
    }
    return open;
}

void EndDialog() { ImGui::EndPopup(); }
