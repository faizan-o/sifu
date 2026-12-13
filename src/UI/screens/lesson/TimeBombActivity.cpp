/* TimeBombActivity.cpp */

#include "TimeBombActivity.h"
#include "../../../types/TimeBomb.h"
#include "../../components/student/StudentWidgets.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <string>

using std::string;
using std::vector;
using namespace Student;

namespace {
    const double PickSeconds = 0.45;       // how long an answer is shown before the next question
    const double BoomSeconds = 1.6;
    const double StoppedSeconds = 1.1;

    const ImVec4 Red = ImVec4(0.74f, 0.29f, 0.22f, 1.0f);
    const ImVec4 RedSoft = ImVec4(0.98f, 0.91f, 0.89f, 1.0f);

    ImU32 U32(ImVec4 c) { return ImGui::ColorConvertFloat4ToU32(c); }

    ImVec4 Mix(ImVec4 a, ImVec4 b, float t) {
        return ImVec4(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, 1.0f);
    }

    double TimeLeft(const TCard& card, const BombRun& run) {
        if (run.startedAt < 0.0)
            return card.bombSeconds;
        const double now = run.endedAt >= 0.0 ? run.endedAt : ImGui::GetTime();
        return std::max(0.0, card.bombSeconds - (now - run.startedAt));
    }

    bool IsRunning(const BombRun& run) { return run.startedAt >= 0.0 && run.endedAt < 0.0; }

    // The clock goes on while the student looks at another card.
    void Tick(const TCard& card, BombRun& run) {
        if (IsRunning(run) && TimeLeft(card, run) <= 0.0) {
            run.exploded = true;
            run.endedAt = run.startedAt + card.bombSeconds;
        }
    }

    // ---- The bomb -----------------------------------------------------------------

    void Spark(ImDrawList* dl, ImVec2 center, float size) {
        const float time = (float)ImGui::GetTime();
        for (int i = 0; i < 8; i++) {
            const float angle = i * 0.785f + time * 3.0f;
            const float length = size * (0.7f + 0.3f * std::sin(time * 23.0f + i * 2.1f));
            dl->AddLine(center, ImVec2(center.x + std::cos(angle) * length, center.y + std::sin(angle) * length),
                IM_COL32(244, 150, 50, 255), size * 0.16f);
        }
        dl->AddCircleFilled(center, size * 0.34f, IM_COL32(255, 226, 130, 255));
    }

    // (x, y) is the middle of the ball, in design pixels.
    void Bomb(const TCard& card, const BombRun& run, float x, float y, float radius) {
        const double left = TimeLeft(card, run);
        const float time = (float)ImGui::GetTime();
        const bool running = IsRunning(run);
        const bool stopped = run.endedAt >= 0.0 && !run.exploded;
        const float danger = running ? std::clamp(1.0f - (float)left / 10.0f, 0.0f, 1.0f) : 0.0f;

        ImVec2 c = At(x, y);
        if (running && left < 5.0) {
            c.x += std::sin(time * 55.0f) * UI::S(2.5f) * danger;
            c.y += std::cos(time * 47.0f) * UI::S(2.0f) * danger;
        }
        // Beats faster and faster near the end
        const float beat = danger * (0.5f + 0.5f * std::sin(time * (6.0f + danger * 14.0f)));
        const float r = UI::S(radius) * (1.0f + 0.05f * beat);
        ImDrawList* dl = ImGui::GetWindowDrawList();

        // Fuse: only the part that has not burnt yet
        const float rest = run.startedAt < 0.0 ? 1.0f : (float)(left / card.bombSeconds);
        const ImVec2 a(c.x + r * 0.78f, c.y - r * 0.92f), b(c.x + r * 1.05f, c.y - r * 1.65f),
            d(c.x + r * 1.65f, c.y - r * 1.35f), e(c.x + r * 1.60f, c.y - r * 0.60f);
        ImVec2 tip = a;
        for (int i = 1; i <= 24; i++) {
            const float t = rest * i / 24.0f, u = 1.0f - t;
            const ImVec2 p(u * u * u * a.x + 3 * u * u * t * b.x + 3 * u * t * t * d.x + t * t * t * e.x,
                u * u * u * a.y + 3 * u * u * t * b.y + 3 * u * t * t * d.y + t * t * t * e.y);
            dl->AddLine(tip, p, IM_COL32(176, 138, 92, 255), r * 0.10f);
            tip = p;
        }

        // Neck and ball
        const ImVec4 dark(0.16f, 0.21f, 0.24f, 1.0f);
        const ImVec4 ball = stopped ? Teal : Mix(dark, Red, beat);
        const auto neck = [&](float along, float side) {
            return ImVec2(c.x + r * (along * 0.64f - side * 0.77f), c.y - r * (along * 0.77f + side * 0.64f));
        };
        dl->AddQuadFilled(neck(0.80f, -0.30f), neck(0.80f, 0.30f), neck(1.20f, 0.26f), neck(1.20f, -0.26f), U32(Mix(ball, White, 0.22f)));
        dl->AddCircleFilled(c, r, U32(ball), 48);
        dl->AddCircleFilled(ImVec2(c.x - r * 0.42f, c.y - r * 0.46f), r * 0.16f, U32(UI::WithAlpha(White, 0.35f)));
        if (running)
            Spark(dl, tip, r * 0.36f);

        const int seconds = (int)std::ceil(left);
        const string text = seconds >= 60 ? std::to_string(seconds / 60) + (seconds % 60 < 10 ? ":0" : ":") + std::to_string(seconds % 60)
            : std::to_string(seconds);
        LabelCentered(text, x, y + radius * 0.08f, radius * 0.56f, White, Font::Bold);
    }

    // `t` goes from 0 to 1.
    void Explosion(float x, float y, float radius, float t) {
        const ImVec2 c = At(x, y);
        const float grow = 1.0f - std::pow(1.0f - t, 3.0f);
        const float r = UI::S(radius) * (0.6f + 2.0f * grow);
        const float alpha = t < 0.5f ? 1.0f : (1.0f - t) * 2.0f;
        const auto color = [alpha](int red, int green, int blue) { return IM_COL32(red, green, blue, (int)(255 * alpha)); };
        ImDrawList* dl = ImGui::GetWindowDrawList();
        for (int i = 0; i < 12; i++) {
            const float angle = i * 0.5236f + t * 0.3f;
            const float length = r * (i % 2 == 0 ? 1.30f : 1.05f);
            dl->AddTriangleFilled(ImVec2(c.x + std::cos(angle) * length, c.y + std::sin(angle) * length),
                ImVec2(c.x + std::cos(angle + 0.28f) * r * 0.7f, c.y + std::sin(angle + 0.28f) * r * 0.7f),
                ImVec2(c.x + std::cos(angle - 0.28f) * r * 0.7f, c.y + std::sin(angle - 0.28f) * r * 0.7f), color(226, 92, 48));
        }
        dl->AddCircleFilled(c, r * 0.80f, color(240, 140, 50), 48);
        dl->AddCircleFilled(c, r * 0.56f, color(252, 204, 92), 48);
        dl->AddCircleFilled(c, r * 0.30f, color(255, 248, 224), 48);
        for (int i = 0; i < 10; i++) {                              // pieces flying off
            const float angle = i * 0.628f + 0.2f;
            const float far = UI::S(radius) * (0.8f + 3.2f * grow) * (0.8f + 0.04f * (i * 7 % 10));
            dl->AddCircleFilled(ImVec2(c.x + std::cos(angle) * far, c.y + std::sin(angle) * far + UI::S(40.0f) * t * t), UI::S(4.0f), color(40, 54, 60));
        }
    }

    // ---- Questions ------------------------------------------------------------------

    float Question(const TCard& card, BombRun& run, float x, float y, float w) {
        const double now = ImGui::GetTime();
        const bool showingPick = run.pickedAt >= 0.0 && now - run.pickedAt < PickSeconds;
        const int index = std::min((int)run.picks.size() - (showingPick ? 1 : 0), (int)run.questions.size() - 1);
        const TBombQuestion& question = card.bombQuestions[run.questions[index]];
        const vector<string> options = SplitOptions(question.options);

        // One dot per question
        ImDrawList* dl = ImGui::GetWindowDrawList();
        for (int i = 0; i < (int)run.questions.size(); i++) {
            const bool answered = i < (int)run.picks.size();
            const bool right = answered && run.picks[i] == card.bombQuestions[run.questions[i]].correct;
            dl->AddCircleFilled(At(x + 6.0f + i * 18.0f, y + 6.0f), UI::S(i == index ? 6.0f : 4.5f), U32(answered ? right ? Teal : Red : i == index ? Amber : Track));
        }
        y += 26.0f;
        y += Wrapped(question.text, x, y, w, 17.0f, Ink, Font::Bold) + 14.0f;

        float textH = 0.0f;
        for (const string& option : options)
            textH = std::max(textH, WrappedHeight(option, w - 36.0f, 12.0f, Font::Medium));
        const float h = textH + 22.0f;
        for (int option : run.orders[index]) {
            const ImVec2 min = At(x, y), max = At(x + w, y + h);
            ImGui::PushID(index * 100 + option);
            ImGui::SetCursorScreenPos(min);
            const bool clicked = ImGui::InvisibleButton("##option", ImVec2(max.x - min.x, max.y - min.y));
            const bool hovered = !showingPick && ImGui::IsItemHovered();
            ImGui::PopID();
            if (hovered)
                ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

            const bool picked = showingPick && run.picks[index] == option;
            const bool right = option == question.correct;
            Box(x, y, w, h, picked ? right ? Mint : RedSoft : Warm, 8);
            if (picked || hovered)
                dl->AddRect(min, max, U32(picked && !right ? Red : UI::WithAlpha(Teal, picked ? 1.0f : 0.5f)), UI::S(8.0f), 0, UI::S(1.5f));
            Wrapped(options[option], x + 18.0f, y + (h - WrappedHeight(options[option], w - 36.0f, 12.0f, Font::Medium)) * 0.5f,
                w - 36.0f, 12.0f, Ink, Font::Medium);
            y += h + 9.0f;

            if (clicked && !showingPick && IsRunning(run)) {
                run.picks.push_back(option);
                run.pickedAt = now;
                if (run.picks.size() == run.questions.size())
                    run.endedAt = now;               // the last answer stops the clock
                break;
            }
        }
        return y;
    }

    float Answers(const TCard& card, const BombRun& run, bool reveal, float x, float y, float w) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        for (int i = 0; i < (int)run.questions.size(); i++) {
            const TBombQuestion& question = card.bombQuestions[run.questions[i]];
            const vector<string> options = SplitOptions(question.options);
            const bool answered = i < (int)run.picks.size();
            const bool right = answered && run.picks[i] == question.correct;
            string text = answered ? "Your answer: " + options[run.picks[i]] : "Not answered in time";
            if (!right && reveal)
                text += "\nRight answer: " + options[question.correct];

            const float textW = w - 62.0f;
            const float titleH = WrappedHeight(question.text, textW, 12.0f, Font::Medium);
            const float h = 26.0f + titleH + WrappedHeight(text, textW, 10.5f);
            Box(x, y, w, h, right ? Mint : answered ? RedSoft : Warm, 8);
            const ImVec2 icon = At(x + 23.0f, y + h * 0.5f);
            if (right) UI::DrawCheck(dl, icon, UI::S(10.0f), U32(Teal));
            else       UI::DrawCross(dl, icon, UI::S(8.0f), U32(answered ? Red : Gray));
            Wrapped(question.text, x + 46.0f, y + 11.0f, textW, 12.0f, Ink, Font::Medium);
            Wrapped(text, x + 46.0f, y + 15.0f + titleH, textW, 10.5f, Gray);
            y += h + 8.0f;
        }
        return y + 6.0f;
    }
}

bool HasBombQuestions(const TCard& card) {
    return std::any_of(card.bombQuestions.begin(), card.bombQuestions.end(), IsBombQuestionReady);
}

void StartBomb(const TCard& card, BombRun& run) {
    static std::mt19937 random{ std::random_device{}() };
    run = BombRun();
    run.startedAt = ImGui::GetTime();
    for (int i = 0; i < (int)card.bombQuestions.size(); i++) {
        if (!IsBombQuestionReady(card.bombQuestions[i]))
            continue;
        vector<int> order;
        for (int o = 0; o < (int)SplitOptions(card.bombQuestions[i].options).size(); o++)
            order.push_back(o);
        if (card.shuffleOptions)
            std::shuffle(order.begin(), order.end(), random);
        run.questions.push_back(i);
        run.orders.push_back(order);
    }
}

bool IsBombOver(const BombRun& run) {
    return run.endedAt >= 0.0 && ImGui::GetTime() - run.endedAt > (run.exploded ? BoomSeconds : StoppedSeconds);
}

int BombScore(const TCard& card, const BombRun& run) {
    int right = 0;
    for (size_t i = 0; i < run.picks.size(); i++)
        right += run.picks[i] == card.bombQuestions[run.questions[i]].correct;
    return right;
}

bool IsBombWon(const TCard& card, const BombRun& run) {
    return !run.exploded && !run.questions.empty() && BombScore(card, run) == (int)run.questions.size();
}

int BombSecondsLeft(const TCard& card, const BombRun& run) { return (int)std::ceil(TimeLeft(card, run)); }

float TimeBombActivity(const TCard& card, BombRun& run, bool submitted, bool reveal, float x, float y, float w) {
    Tick(card, run);
    if (submitted)
        return Answers(card, run, reveal, x, y, w);

    const float middle = x + w * 0.5f;
    if (run.startedAt < 0.0) {
        const int count = (int)std::count_if(card.bombQuestions.begin(), card.bombQuestions.end(), IsBombQuestionReady);
        Box(x, y, w, 270.0f, Warm, 10);
        Bomb(card, run, middle, y + 138.0f, 56.0f);
        LabelCentered(count == 0 ? "This bomb has no questions yet." : Count(count, "question", "questions") + Dot + Count(card.bombSeconds, "second", "seconds"),
            middle, y + 222.0f, 14.0f, Ink, Font::Bold);
        if (count > 0)
            LabelCentered("Answer them all before the fuse burns down.", middle, y + 244.0f, 10.5f, Gray);
        return y + 284.0f;
    }

    if (run.endedAt >= 0.0) {
        const float t = (float)((ImGui::GetTime() - run.endedAt) / BoomSeconds);
        Box(x, y, w, 300.0f, run.exploded ? RedSoft : Mint, 10);
        if (run.exploded) {
            Explosion(middle, y + 135.0f, 56.0f, std::clamp(t, 0.0f, 1.0f));
            LabelCentered("BOOM! Time is up.", middle, y + 270.0f, 20.0f, Red, Font::Bold);
        }
        else {
            Bomb(card, run, middle, y + 148.0f, 56.0f);
            LabelCentered("Stopped in time!", middle, y + 256.0f, 20.0f, Teal, Font::Bold);
        }
        return y + 314.0f;
    }

    // The bomb on the left, the question next to it
    const float bombW = 190.0f;
    Bomb(card, run, x + 66.0f, y + 130.0f, 52.0f);
    LabelCentered("seconds left", x + 66.0f, y + 204.0f, 10.0f, Gray);
    return std::max(Question(card, run, x + bombW, y, w - bombW), y + 220.0f) + 10.0f;
}
