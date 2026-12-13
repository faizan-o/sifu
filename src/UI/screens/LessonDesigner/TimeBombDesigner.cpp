/* TimeBombDesigner.cpp
 *
 * "Time bomb" designer: the time, and questions with their options in one line,
 * separated by commas.
 */

#include "LessonDesigner.h"
#include "DesignerState.h"
#include "../../../types/TimeBomb.h"
#include "../../components/standalone/designer-widgets/DesignerWidgets.h"
#include "../../components/shared/constants/Colors.h"
#include "../../components/shared/fonts/Font.h"

#include <algorithm>
#include <cstdlib>
#include <string>
#include <imgui.h>

using namespace UI;

namespace {
    ImU32 U32(const ImVec4& c) { return ImGui::ColorConvertFloat4ToU32(c); }

    void TimeDropdown(int& seconds, float width) {
        static const char* const Labels[] = { "10 seconds", "20 seconds", "30 seconds", "45 seconds", "1 minute", "1.5 minutes", "2 minutes", "3 minutes", "5 minutes" };
        static const int Values[] = { 10, 20, 30, 45, 60, 90, 120, 180, 300 };
        const int count = (int)(sizeof(Values) / sizeof(Values[0]));
        int index = 0;                 // the nearest one, for times typed into the file
        for (int i = 1; i < count; i++)
            if (std::abs(Values[i] - seconds) < std::abs(Values[index] - seconds))
                index = i;
        if (Dropdown("##time", index, Labels, count, width))
            seconds = Values[index];
    }

    // The options as students see them. A click marks the right one.
    void OptionChips(TBombQuestion& question, const vector<string>& options, float width) {
        const float px = 12.0f, height = S(30.0f), gap = S(8.0f);
        const ImVec2 start = ImGui::GetCursorScreenPos();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        float x = start.x, y = start.y;
        for (int i = 0; i < (int)options.size(); i++) {
            const bool right = i == question.correct;
            const float before = right ? S(30.0f) : S(14.0f);
            const string text = FitLabel(options[i], Font::Medium, px, width - before - S(14.0f));
            const ImVec2 size = MeasureText(text, Font::Medium, px);
            const float chipW = before + size.x + S(14.0f);
            if (x > start.x && x + chipW > start.x + width) {
                x = start.x;
                y += height + gap;
            }
            ImGui::PushID(i);
            ImGui::SetCursorScreenPos(ImVec2(x, y));
            if (ImGui::InvisibleButton("##chip", ImVec2(chipW, height)))
                question.correct = i;
            HandCursorIfHovered();
            ImGui::PopID();

            const ImVec2 max(x + chipW, y + height);
            dl->AddRectFilled(ImVec2(x, y), max, U32(right ? Colors::PrimaryLightBackground : Colors::Neutral), height * 0.5f);
            if (right) {
                dl->AddRect(ImVec2(x, y), max, U32(Colors::PrimaryLightColor), height * 0.5f, 0, S(1.5f));
                DrawCheck(dl, ImVec2(x + S(17.0f), y + height * 0.5f), S(9.0f), U32(Colors::PrimaryLightColor));
            }
            DrawLabel(ImVec2(x + before, y + (height - size.y) * 0.5f), text, px, Font::Medium, Colors::PrimaryDarkColor);
            x += chipW + gap;
        }
        ImGui::SetCursorScreenPos(start);
        ImGui::Dummy(ImVec2(width, y + height - start.y));
    }

    // True when "Remove" was pressed.
    bool QuestionFields(TBombQuestion& question, int number, bool removable, float width) {
        bool remove = false;
        ImGui::PushID(question.id);
        const float left = ImGui::GetCursorPosX();
        FieldLabel(("Question " + std::to_string(number)).c_str());
        if (removable) {
            const ImVec2 size = MeasureText("Remove", Font::Medium, 11.5f);
            ImGui::SameLine(left + width - size.x - S(5.0f) - size.y * 0.45f);
            remove = LinkButton("##remove", "Remove", Colors::Gray, 11.5f, true);
        }
        TextField("##question", question.text, width, "Which type stores whole numbers?");

        const vector<string> before = SplitOptions(question.options);
        if (TextField("##options", question.options, width, "Options, separated by commas: int, float, string")) {
            // The right option stays the right one when others are added before it.
            const vector<string> now = SplitOptions(question.options);
            if (question.correct < (int)before.size()) {
                const auto same = std::find(now.begin(), now.end(), before[question.correct]);
                if (same != now.end())
                    question.correct = (int)(same - now.begin());
            }
            question.correct = std::clamp(question.correct, 0, std::max(0, (int)now.size() - 1));
        }

        const vector<string> options = SplitOptions(question.options);
        if (options.size() >= 2) {
            Gap(2.0f);
            OptionChips(question, options, width);
        }
        ImGui::PopID();
        return remove;
    }
}

void TimeBombDesignerScreen(TCard& card) {
    DesignerPageTitle("Time bomb");
    BeginScrollArea(DesignerFooterHeight());
    BeginPanel("##time_bomb_panel");

    const float width = ImGui::GetContentRegionAvail().x;

    FieldLabel("Exercise title");
    TextField("##exercise_title", card.heading, width, "Stop the bomb!");
    Gap(10.0f);

    FieldLabel("Time for all questions");
    TimeDropdown(card.bombSeconds, width);
    Gap(12.0f);

    SectionLabel("QUESTIONS");
    Hint("Type the options in one line, separated by commas. Then click the right one.");
    Gap(6.0f);

    int removeIndex = -1;
    int unfinished = 0;
    for (int i = 0; i < (int)card.bombQuestions.size(); i++) {
        if (QuestionFields(card.bombQuestions[i], i + 1, card.bombQuestions.size() > 1, width))
            removeIndex = i;
        unfinished += !IsBombQuestionReady(card.bombQuestions[i]);
        Gap(12.0f);
    }
    if (removeIndex >= 0)
        card.bombQuestions.erase(card.bombQuestions.begin() + removeIndex);

    if (FlatButton("+ Add question", ImVec2(S(140.0f), S(36.0f)), ButtonKind::Soft, false,
        (int)card.bombQuestions.size() < MaxBombQuestions))
        card.bombQuestions.push_back({ Designer().course.NewId() });
    if (unfinished > 0) {
        Gap(6.0f);
        Hint("Questions without a text or with fewer than two options are not shown to students.");
    }

    Gap(10.0f);
    CheckToggle("Shuffle the options", card.shuffleOptions);
    Gap(4.0f);
    CheckToggle("Students can retry this activity", card.allowRetry);

    EndPanel();
    EndScrollArea();

    DesignerFooter("Preview exercise");
}
