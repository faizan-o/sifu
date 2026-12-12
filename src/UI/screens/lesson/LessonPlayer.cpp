/* LessonPlayer.cpp */

#include "LessonPlayer.h"
#include "../../components/shared/image/Image.h"
#include "../../components/student/StudentWidgets.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <map>
#include <random>
#include <set>
#include <vector>

using std::string;
using std::vector;
using namespace Student;
using UI::ButtonKind;

namespace {
    const ImVec4 Red = ImVec4(0.74f, 0.29f, 0.22f, 1.0f);
    const ImVec4 RedSoft = ImVec4(0.98f, 0.91f, 0.89f, 1.0f);

    const float PanelTop = 142.0f;
    const float PanelHeight = 537.0f;
    const float Pad = 28.0f;

    // What the student did on one question since the lesson was opened.
    struct Answer {
        vector<int> order;       // options or steps as shown, as indexes into the card
        std::set<int> chosen;    // multiple choice: indexes into card.options
        bool submitted = false;
        bool correct = false;
    };

    int g_Index = 0;
    bool g_Preview = false;              // opened from the designer: record nothing
    std::map<int, Answer> g_Answers;     // by card id
    bool g_ScrollUp = false;             // another card was opened
    bool g_ScrollDown = false;           // show the feedback that just appeared
    bool g_Playing = true;
    float g_AnimationTime = 0.0f;

    ImU32 U32(ImVec4 c) { return ImGui::ColorConvertFloat4ToU32(c); }

    // ---- Questions ---------------------------------------------------------------

    // Cards that can be right or wrong. A question without a right answer is just read.
    bool IsQuestion(const TCard& card) {
        if (card.type == CardType::Ordering)
            return card.items.size() >= 2;
        return card.type == CardType::MultipleChoice &&
            std::any_of(card.options.begin(), card.options.end(), [](const TAnswerOption& o) { return o.correct; });
    }

    bool InRightOrder(const TCard& card, const vector<int>& order) {
        for (size_t i = 0; i < order.size(); i++)
            if (card.items[order[i]].text != card.items[i].text)     // equal steps can be swapped
                return false;
        return true;
    }

    Answer& AnswerFor(const TCard& card) {
        const size_t count = card.type == CardType::Ordering ? card.items.size() : card.options.size();
        Answer& answer = g_Answers[card.id];
        if (answer.order.size() == count)
            return answer;

        answer = Answer();
        for (size_t i = 0; i < count; i++)
            answer.order.push_back((int)i);

        static std::mt19937 random{ std::random_device{}() };
        if (card.type == CardType::Ordering) {
            for (int tries = 0; tries < 20 && InRightOrder(card, answer.order); tries++)
                std::shuffle(answer.order.begin(), answer.order.end(), random);
        }
        else if (card.shuffleOptions) {
            std::shuffle(answer.order.begin(), answer.order.end(), random);
        }
        return answer;
    }

    bool IsRight(const TCard& card, const Answer& answer) {
        if (card.type == CardType::Ordering)
            return InRightOrder(card, answer.order);
        for (int i = 0; i < (int)card.options.size(); i++)
            if (card.options[i].correct != (answer.chosen.count(i) > 0))
                return false;
        return true;
    }

    // ---- Parts of a card -----------------------------------------------------------
    // Drawn in a child window, so positions start at the panel's top left corner.
    // Each part returns the y below it.

    string Title(const TCard& card) {
        const string& title = card.type == CardType::MultipleChoice ? card.question : card.heading;
        return title.empty() ? card.title : title;
    }

    float CardTitle(const char* tag, const string& title, float w, float px) {
        Tag(tag, Pad, 24);
        return 64.0f + Wrapped(title, Pad, 64, std::min(w, 640.0f), px, Ink, Font::Bold);
    }

    // The card's image inside a mint box of this size. False when there is none.
    bool CardImage(const Lesson& lesson, const TCard& card, float y, float w, float h) {
        static std::set<string> unreadable;
        if (!card.showImage || card.imagePath.empty())
            return false;

        string path = card.imagePath;
        for (const TAsset& asset : lesson.course->assets)
            if (asset.path == card.imagePath)
                path = asset.resolvedPath;
        std::error_code ec;
        if (unreadable.count(path) || !std::filesystem::exists(std::filesystem::u8path(path), ec))
            return false;

        Box(Pad, y, w, h, Mint, 10);
        ImGui::SetCursorScreenPos(At(Pad, y));
        if (Image::DrawImage(path, ImVec2(w * CurrentPage().sx, h * CurrentPage().sy), ImVec2(0.02f, 0.02f), ImVec2(0.05f, 0.05f)))
            return true;
        unreadable.insert(path);
        return false;
    }

    // "Key idea: ..." and everything after it is shown apart from the rest.
    void SplitBody(const string& body, string& lead, string& text, string& keyIdea) {
        const string marker = "key idea:";
        string rest;
        size_t start = 0;
        while (start <= body.size()) {
            const size_t end = std::min(body.find('\n', start), body.size());
            const string line = body.substr(start, end - start);
            string lower = line.substr(0, marker.size());
            for (char& c : lower)
                c = (char)std::tolower((unsigned char)c);
            if (lower == marker) {
                keyIdea = body.substr(start + marker.size());
                keyIdea.erase(0, keyIdea.find_first_not_of(" \n"));
                break;
            }
            rest += line + "\n";
            start = end + 1;
        }
        while (!rest.empty() && rest.back() == '\n')
            rest.pop_back();

        // With several lines, the first one introduces the others.
        const size_t firstEnd = rest.find('\n');
        if (firstEnd == string::npos) {
            text = rest;
        }
        else {
            lead = rest.substr(0, firstEnd);
            text = rest.substr(rest.find_first_not_of('\n', firstEnd));
        }
    }

    float ReadingCard(const Lesson& lesson, const TCard& card, float w) {
        const bool animation = card.type == CardType::Animation;
        string lead, text, keyIdea;
        SplitBody(card.body, lead, text, keyIdea);

        float y = CardTitle(animation ? "WATCH IT MOVE" : "DISCOVER A CONCEPT", Title(card), w, 28.0f) + 9.0f;
        if (!lead.empty())
            y += Wrapped(lead, Pad, y, 640, 15.0f, Gray) + 16.0f;
        if (!text.empty())
            y += Wrapped(text, Pad, y, 560, 12.0f, Ink) + 8.0f;
        y += 18.0f;

        const float h = 201.0f;
        if (animation) {
            if (g_Playing)
                g_AnimationTime += ImGui::GetIO().DeltaTime;
            Box(Pad, y, w, h, Mint, 10);
            MotionPlot(Pad + w * 0.2f, y + 20, w * 0.6f, h - 40, std::fmod(g_AnimationTime / 3.0f, 1.0f), false);
            ImGui::SetCursorScreenPos(At(Pad, y));
            if (ImGui::InvisibleButton("##animation", ImVec2(w * CurrentPage().sx, h * CurrentPage().sy)))
                g_Playing = !g_Playing;
            UI::HandCursorIfHovered();
            Label(g_Playing ? "Click to pause" : "Click to play", Pad + 14, y + h - 14, 9.0f, Teal);
        }
        else if (!CardImage(lesson, card, y, w, h)) {
            // No image: the deck's symbol, or its drawing from the lesson list.
            if (lesson.deck->icon.empty()) {
                PlotThumbnail(ImVec2(Pad * CurrentPage().sx, y * CurrentPage().sy), ImVec2(w * CurrentPage().sx, h * CurrentPage().sy),
                    LessonPlot(lesson), PlotTint::Green, UI::S(10.0f));
            }
            else {
                Box(Pad, y, w, h, Mint, 10);
                LabelCentered(lesson.deck->icon, Pad + w * 0.5f, y + h * 0.5f, 54.0f, Teal, Font::Bold, w - 40.0f);
            }
        }
        y += h + 20.0f;

        if (!keyIdea.empty()) {
            Tag("KEY IDEA", Pad, y);
            y += 34.0f;
            y += Wrapped(keyIdea, Pad, y, 680, 15.0f, Ink, Font::Bold) + 24.0f;
        }
        return y;
    }

    // "Correct" or "Not this one" at the right end of a row.
    void RowResult(float y, float h, float w, const char* text, bool good) {
        const ImVec4 color = good ? Teal : Red;
        const float x = Pad + w - 20.0f - LabelWidth(text, 9.0f, Font::Bold);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 icon = At(x - 9.0f, y + h * 0.5f);
        if (good) UI::DrawCheck(dl, icon, UI::S(8.0f), U32(color));
        else      UI::DrawCross(dl, icon, UI::S(6.0f), U32(color));
        Label(text, x, y + h * 0.5f, 9.0f, color, Font::Bold);
    }

    // All rows are as high as the longest text needs.
    float RowHeight(const vector<string>& texts, float textW) {
        float height = 0.0f;
        for (const string& text : texts)
            height = std::max(height, WrappedHeight(text, textW, 11.5f, Font::Medium));
        return 28.0f + std::max(height, WrappedHeight("A", textW, 11.5f));
    }

    void RowText(const string& text, float x, float y, float h, float w, bool bold) {
        ImFont* font = bold ? Font::Medium : Font::Regular;
        Wrapped(text, x, y + (h - WrappedHeight(text, w, 11.5f, font)) * 0.5f, w, 11.5f, Ink, font);
    }

    float Feedback(float y, float w, bool correct, const string& text) {
        const float h = text.empty() ? 42.0f : 50.0f + WrappedHeight(text, w - 28.0f, 10.5f);
        Box(Pad, y, w, h, correct ? Mint : RedSoft, 8);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 icon = At(Pad + 20.0f, y + 21.0f);
        if (correct) UI::DrawCheck(dl, icon, UI::S(10.0f), U32(Teal));
        else         UI::DrawCross(dl, icon, UI::S(8.0f), U32(Red));
        Label(correct ? "Exactly right!" : "Not quite", Pad + 33.0f, y + 21.0f, 13.5f, correct ? Teal : Red, Font::Bold);
        if (!text.empty())
            Wrapped(text, Pad + 14.0f, y + 37.0f, w - 28.0f, 10.5f, Ink);
        return y + h + 14.0f;
    }

    string Letter(int index) { return index < 26 ? string(1, (char)('A' + index)) : std::to_string(index + 1); }

    float ChoiceCard(const Lesson& lesson, const TCard& card, Answer& answer, float w) {
        const bool question = IsQuestion(card);
        float y = CardTitle("CHECK YOUR UNDERSTANDING", Title(card), w, 25.0f) + 6.0f;
        Label(card.allowMultiple ? "Choose every answer that fits." : "Choose one answer.", Pad, y + 9.0f, 11.5f, Gray);
        y += 34.0f;
        if (CardImage(lesson, card, y, w, 150))
            y += 164.0f;

        vector<string> texts;
        for (const TAnswerOption& option : card.options)
            texts.push_back(option.text);
        const float textW = w - 62.0f - 120.0f;
        const float h = RowHeight(texts, textW);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        string right;
        for (int i = 0; i < (int)answer.order.size(); i++) {
            const int index = answer.order[i];
            const TAnswerOption& option = card.options[index];
            const bool chosen = answer.chosen.count(index) > 0;
            if (option.correct)
                right += (right.empty() ? "" : ", ") + Letter(i);

            ImGui::PushID(option.id);
            ImGui::SetCursorScreenPos(At(Pad, y));
            const bool clicked = ImGui::InvisibleButton("##option", ImVec2(w * CurrentPage().sx, h * CurrentPage().sy));
            const bool hovered = question && !answer.submitted && ImGui::IsItemHovered();
            ImGui::PopID();
            if (hovered)
                ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            if (clicked && question && !answer.submitted) {
                if (chosen)
                    answer.chosen.erase(index);
                else {
                    if (!card.allowMultiple)
                        answer.chosen.clear();
                    answer.chosen.insert(index);
                }
            }

            const bool good = answer.submitted && option.correct;
            const bool bad = answer.submitted && chosen && !option.correct;
            Box(Pad, y, w, h, bad ? RedSoft : good || (chosen && !answer.submitted) ? Mint : Warm, 7);
            if (hovered)
                dl->AddRect(At(Pad, y), At(Pad + w, y + h), U32(UI::WithAlpha(Teal, 0.4f)), UI::S(7.0f));

            const ImVec2 radio = At(Pad + 20.0f, y + h * 0.5f);
            dl->AddCircle(radio, UI::S(5.5f), U32(bad ? Red : chosen || good ? Teal : Gray), 0, UI::S(1.3f));
            if (chosen)
                dl->AddCircleFilled(radio, UI::S(5.5f), U32(bad ? Red : Teal));
            Label(Letter(i), Pad + 43.0f, y + h * 0.5f, 11.5f, Ink, chosen ? Font::Medium : nullptr);
            RowText(option.text, Pad + 61.0f, y, h, textW, chosen);

            if (good)     RowResult(y, h, w, "Correct", true);
            else if (bad) RowResult(y, h, w, "Not this one", false);
            y += h + 9.0f;
        }

        if (answer.submitted) {
            string text = answer.correct ? "" : "The right answer is " + right + ".";
            if (card.showExplanation && !card.explanation.empty())
                text += (text.empty() ? "" : "\n") + card.explanation;
            y = Feedback(y + 14.0f, w, answer.correct, text);
        }
        return y;
    }

    float OrderingCard(const TCard& card, Answer& answer, float w) {
        float y = CardTitle("PUT IT IN ORDER", Title(card), w, 25.0f) + 6.0f;
        y += Wrapped(card.instructions.empty() ? "Put the steps in the right order." : card.instructions, Pad, y, 680, 11.5f, Gray) + 8.0f;
        if (!answer.submitted)
            Label("Drag a step up or down to move it.", Pad, y + 8.0f, 9.5f, Teal);
        y += 24.0f;

        vector<string> texts;
        for (const TOrderItem& item : card.items)
            texts.push_back(item.text);
        const float textW = w - 70.0f - 120.0f;
        const float h = RowHeight(texts, textW);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const int count = (int)answer.order.size();
        int swapWith = -1, swapFrom = -1;
        for (int i = 0; i < count; i++) {
            const TOrderItem& item = card.items[answer.order[i]];
            const ImVec2 min = At(Pad, y);
            const ImVec2 max = At(Pad + w, y + h);

            // The id belongs to the step, so the drag follows it through the list.
            ImGui::PushID(item.id);
            ImGui::SetCursorScreenPos(min);
            ImGui::InvisibleButton("##step", ImVec2(max.x - min.x, max.y - min.y));
            ImGui::PopID();
            const bool dragging = !answer.submitted && ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left, 2.0f);
            if (!answer.submitted && (dragging || ImGui::IsItemHovered()))
                ImGui::SetMouseCursor(dragging ? ImGuiMouseCursor_ResizeNS : ImGuiMouseCursor_Hand);
            if (dragging) {
                const float mouseY = ImGui::GetIO().MousePos.y;
                if (mouseY < min.y && i > 0)              { swapFrom = i; swapWith = i - 1; }
                else if (mouseY > max.y && i < count - 1) { swapFrom = i; swapWith = i + 1; }
            }

            const bool right = item.text == card.items[i].text;
            Box(Pad, y, w, h, answer.submitted ? (right ? Mint : RedSoft) : dragging ? Mint : Warm, 7);
            if (dragging)
                dl->AddRect(min, max, U32(UI::WithAlpha(Teal, 0.4f)), UI::S(7.0f));
            if (!answer.submitted)
                UI::DrawGrip(dl, At(Pad + 17.0f, y + h * 0.5f), UI::S(12.0f), U32(UI::WithAlpha(Gray, 0.8f)));
            LabelCentered(std::to_string(i + 1), Pad + 43.0f, y + h * 0.5f, 12.0f, Teal, Font::Bold);
            RowText(item.text, Pad + 64.0f, y, h, textW, dragging);
            if (answer.submitted)
                RowResult(y, h, w, right ? "Correct" : "Wrong place", right);
            y += h + 9.0f;
        }
        if (swapWith >= 0)
            std::swap(answer.order[swapFrom], answer.order[swapWith]);

        if (answer.submitted) {
            string text = "Every step is where it belongs.";
            if (!answer.correct) {
                int placed = 0;
                for (int i = 0; i < count; i++)
                    placed += card.items[answer.order[i]].text == card.items[i].text;
                text = placed == 0 ? "None of the steps is in the right place yet."
                    : "The steps marked correct are already in the right place.";
                if (!card.allowRetry) {
                    text = "The right order is:";
                    for (int i = 0; i < count; i++)
                        text += "\n" + std::to_string(i + 1) + ". " + card.items[i].text;
                }
            }
            y = Feedback(y + 14.0f, w, answer.correct, text);
        }
        return y;
    }

    // ---- Moving on --------------------------------------------------------------------

    void GoTo(const Lesson& lesson, int index) {
        g_Index = index;
        g_AnimationTime = 0.0f;
        g_ScrollUp = true;
        g_ScrollDown = false;
        if (!g_Preview)
            SetCurrentCard(lesson, lesson.deck->cards[index].id);
    }

    PlayerEvent NextCard(const Lesson& lesson) {
        const vector<TCard>& cards = lesson.deck->cards;
        if (!g_Preview)
            FinishCard(lesson, cards[g_Index].id);
        if (g_Index + 1 < (int)cards.size()) {
            GoTo(lesson, g_Index + 1);
            return PlayerEvent::CardChanged;
        }
        if (g_Preview || LessonPercent(lesson) == 100)
            return PlayerEvent::Finished;

        // Cards that were added to the course later, or skipped.
        const LessonProgress* p = FindProgress(lesson);
        for (int i = 0; i < (int)cards.size(); i++) {
            if (!p->done.count(cards[i].id)) {
                GoTo(lesson, i);
                break;
            }
        }
        return PlayerEvent::CardChanged;
    }

    const char* LastButton() { return g_Preview ? "End preview" : "Finish lesson"; }

    // The line at the bottom of a question's panel.
    PlayerEvent QuestionButtons(const Lesson& lesson, const TCard& card, Answer& answer, float x, float w) {
        const float y = 630.0f;
        const float right = x + w;
        if (!answer.submitted) {
            const bool ready = card.type == CardType::Ordering || !answer.chosen.empty();
            Label(ready ? "Ready? Check your answer." : "Choose an answer to continue.", x, y + 16.5f, 9.5f, Gray);
            if (Button("Check answer", right - 159, y, 159, 33, ButtonKind::Primary, false, ready)) {
                answer.submitted = true;
                answer.correct = IsRight(card, answer);
                g_ScrollDown = true;
                if (!g_Preview)
                    RecordAnswer(lesson, card.id, answer.correct);
                return PlayerEvent::CardChanged;
            }
            return PlayerEvent::None;
        }

        UI::DrawCheck(ImGui::GetWindowDrawList(), At(x + 5.0f, y + 16.5f), UI::S(8.0f), U32(Teal));
        Label("Answer submitted", x + 14.0f, y + 16.5f, 9.5f, Teal, Font::Medium);
        if (card.type == CardType::Ordering && !answer.correct && card.allowRetry &&
            Button("Try again", right - 159 - 130, y, 120, 33, ButtonKind::Neutral))
            answer.submitted = false;
        const bool last = g_Index + 1 == (int)lesson.deck->cards.size();
        if (Button(last ? LastButton() : "Continue", right - 159, y, 159, 33, ButtonKind::Primary, true))
            return NextCard(lesson);
        return PlayerEvent::None;
    }
}

void OpenPlayer(const Lesson& lesson, int index, bool preview) {
    g_Preview = preview;
    g_Answers.clear();
    g_Playing = true;
    GoTo(lesson, std::clamp(index, 0, (int)lesson.deck->cards.size() - 1));
}

ImVec4 PlayerBackground(const Lesson& lesson) {
    const vector<TCard>& cards = lesson.deck->cards;
    const int background = g_Index < (int)cards.size() ? cards[g_Index].background : 0;
    return background == 1 ? White : background == 2 ? Mint : Warm;
}

PlayerEvent LessonPlayer(const Lesson& lesson) {
    const vector<TCard>& cards = lesson.deck->cards;
    const int count = (int)cards.size();
    if (count == 0)
        return PlayerEvent::Finished;
    g_Index = std::clamp(g_Index, 0, count - 1);
    const TCard& card = cards[g_Index];
    const bool question = IsQuestion(card);

    // Layout chosen in the designer: centered, left aligned or wide
    const float w = card.layout == 2 ? 1000.0f : 813.0f;
    const float x = card.layout == 0 ? 143.5f : 50.0f;
    const float inner = w - Pad * 2.0f;

    // Progress line
    string name = lesson.deck->name;
    for (char& c : name)
        c = (char)std::toupper((unsigned char)c);
    Label(name, x, 96, 8.0f, Teal, Font::Bold, 500);
    const char* const type = card.type == CardType::Ordering ? "Put in order" : CardTypeName(card.type);
    LabelRight((card.showCardNumber ? "Card " + std::to_string(g_Index + 1) + " of " + std::to_string(count) + " " + Dot + " " : "") + type,
        x + w, 96, 8.5f, Gray);
    ProgressBar(x, 115, w, 100.0f * (g_Index + 1) / count, ImVec4(0.89f, 0.90f, 0.87f, 1.0f));

    // The card. Its content scrolls when it is longer than the panel.
    Box(x, PanelTop, w, PanelHeight, White, 12, true);
    Answer& answer = AnswerFor(card);
    const float height = (question ? 478.0f : PanelHeight) - 2.0f;
    ImGui::PushID(card.id);
    ImGui::SetCursorScreenPos(At(x, PanelTop + 1.0f));
    ImGui::BeginChild("##card", ImVec2(w * CurrentPage().sx, height * CurrentPage().sy));
    if (g_ScrollUp)
        ImGui::SetScrollY(0.0f);
    g_ScrollUp = false;
    float bottom = 0.0f;
    switch (card.type) {
    case CardType::Explanation:
    case CardType::Animation:      bottom = ReadingCard(lesson, card, inner); break;
    case CardType::MultipleChoice: bottom = ChoiceCard(lesson, card, answer, inner); break;
    case CardType::Ordering:       bottom = OrderingCard(card, answer, inner); break;
    }
    ImGui::SetCursorPos(ImVec2(0.0f, 0.0f));
    ImGui::Dummy(ImVec2(1.0f, (bottom - 4.0f) * CurrentPage().sy));
    if (g_ScrollDown && answer.submitted) {
        ImGui::SetScrollHereY(1.0f);
        g_ScrollDown = false;
    }
    ImGui::EndChild();
    ImGui::PopID();

    PlayerEvent event = PlayerEvent::None;
    const LessonProgress* progress = g_Preview ? nullptr : FindProgress(lesson);
    const bool done = g_Preview || (progress && progress->done.count(card.id) > 0);
    if (question)
        event = QuestionButtons(lesson, card, answer, x + Pad, inner);

    // Under the card. A question can only be passed once it was answered.
    if (g_Index > 0 && card.allowNavigation && event == PlayerEvent::None &&
        Button("\xE2\x80\xB9 Previous card", x, 705, 130, 33, ButtonKind::Outline)) {
        GoTo(lesson, g_Index - 1);
        event = PlayerEvent::CardChanged;
    }
    LabelCentered("Take your time. Every idea is worth exploring.", x + w * 0.5f, 721, 8.5f, Gray);
    const bool canPass = !question || (done && !answer.submitted);
    if (canPass && event == PlayerEvent::None &&
        Button(g_Index + 1 == count ? LastButton() : "Next card", x + w - 131, 705, 131, 33, ButtonKind::Primary, true))
        event = NextCard(lesson);
    return event;
}
