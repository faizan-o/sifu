/* SettingsDialog.cpp */

#include "SettingsDialog.h"
#include "Dialog.h"
#include "../components/standalone/designer-widgets/DesignerWidgets.h"
#include "../../backend/storage/Progress.h"

#include <imgui.h>

using namespace UI;

namespace {
    const char* const PopupId = "##settings";
    const char* const Goals[] = { "1 hour", "2 hours", "3 hours", "4 hours", "5 hours", "6 hours", "8 hours", "10 hours", "15 hours" };
    const int GoalMinutes[] = { 60, 120, 180, 240, 300, 360, 480, 600, 900 };
    const int GoalCount = 9;

    bool g_Open = false;
    StudentProfile g_Edited;
    int g_Goal = 0;
}

void OpenSettings() {
    g_Open = true;
    g_Edited = Profile();
    g_Goal = 0;
    for (int i = 0; i < GoalCount; i++)      // closest choice not above the saved goal
        if (GoalMinutes[i] <= g_Edited.weeklyGoalMinutes)
            g_Goal = i;
}

void RenderSettings() {
    if (g_Open) {
        g_Open = false;
        ImGui::OpenPopup(PopupId);
    }
    if (!BeginDialog(PopupId, "Settings"))
        return;

    const float width = ImGui::GetContentRegionAvail().x;
    FieldLabel("Your name");
    TextField("##name", g_Edited.name, width, "e.g. Maya Chen");
    Gap(8.0f);
    FieldLabel("About you");
    TextField("##about", g_Edited.about, width, "e.g. Student, Physics");
    Gap(8.0f);
    FieldLabel("Weekly goal");
    Dropdown("##goal", g_Goal, Goals, GoalCount, width);
    Gap(14.0f);

    const float gap = S(10.0f);
    const ImVec2 button((width - gap) * 0.5f, S(36.0f));
    bool save = false;
    if (FlatButton("Cancel", button, ButtonKind::Neutral))
        ImGui::CloseCurrentPopup();
    ImGui::SameLine(0.0f, gap);
    if (FlatButton("Save", button, ButtonKind::Primary)) {
        save = true;
        ImGui::CloseCurrentPopup();
    }
    EndDialog();

    if (save) {
        if (g_Edited.name.find_first_not_of(' ') == std::string::npos)
            g_Edited.name = "Student";
        g_Edited.weeklyGoalMinutes = GoalMinutes[g_Goal];
        SetProfile(g_Edited);
        std::string error;
        if (!SaveProgress(error))
            ShowNotice("Your settings were not saved", error);
    }
}
