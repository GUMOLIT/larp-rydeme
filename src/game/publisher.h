// Puts a page's words, switches and bars where the layouts look for them: the phone's data store.
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include <string>

#include "sdk/inc/natives.h"
#include "../names.h"
#include "../screen.h"

class Publisher {
public:
    void begin() {
        const Hash box = DATABINDING::_DATABINDING_ADD_DATA_CONTAINER_FROM_PATH_BY_HASH(0, names::joaat("larprydeme"));
        root_ = static_cast<int>(box);
        for (int i = 0; i < pages::kTextCount; i++) turns_[at(i)] = number(std::string("t_") + pages::kTextNames[i]);
        for (int i = 0; i < pages::kNumberCount; i++) numbers_[at(i)] = number(pages::kNumberNames[i]);
        for (int i = 0; i < pages::kSwitchCount; i++) switches_[at(i)] = flag(pages::kSwitchNames[i]);
        for (int i = 0; i < pages::kSizeCount; i++)
            sizes_[at(i)] = decimal(pages::kSizeNames[i]);
        for (int i = 0; i < pages::kPlaceCount; i++) {
            const std::string name = pages::kPlaceNames[i];
            across_[at(i)] = decimal("x_" + name), down_[at(i)] = decimal("y_" + name);
        }
        tileFocused_ = flag("tile_focused");
    }

    void show(const rydeme::View& view, int focus) {
        for (int i = 0; i < pages::kTextCount; i++) say(i, view.texts[at(i)]);
        for (int i = 0; i < pages::kSwitchCount; i++) write(switches_[at(i)], switchNow_[at(i)], view.switches[at(i)]);
        for (int i = 0; i < pages::kSizeCount; i++) write(sizes_[at(i)], sizeNow_[at(i)], std::round(view.sizes[at(i)]));
        for (int i = 0; i < pages::kPlaceCount; i++) {
            write(across_[at(i)], acrossNow_[at(i)], std::round(view.places[at(i)].x - pages::kHalfWidth[i]));
            write(down_[at(i)], downNow_[at(i)], std::round(view.places[at(i)].y - pages::kHalfHeight[i]));
        }
        const bool choosing = view.on(pages::Switch::Choices);
        write(numbers_[at(static_cast<int>(pages::Number::Focus))], focusNow_, choosing ? 0 : focus);
        write(numbers_[at(static_cast<int>(pages::Number::ChoiceFocus))], choiceFocusNow_, choosing ? focus : 0);
        write(numbers_[at(static_cast<int>(pages::Number::Page))], pageNow_, static_cast<int>(view.page));
    }

    void tileFocused(bool focused) { write(tileFocused_, tileFocusedNow_, focused); }

    // Everything is written again at the next show: a loaded save can start with an empty data store.
    void forget() {
        switchNow_ = {}, sizeNow_ = {}, acrossNow_ = {}, downNow_ = {};
        focusNow_ = choiceFocusNow_ = pageNow_ = {};
        tileFocusedNow_ = {};
        for (int i = 0; i < pages::kTextCount; i++) DATABINDING::_DATABINDING_WRITE_DATA_INT(turns_[at(i)], turnNow_[at(i)]);
    }

private:
    static size_t at(int i) { return static_cast<size_t>(i); }
    int number(const std::string& name) { return static_cast<int>(DATABINDING::_DATABINDING_ADD_DATA_INT_BY_HASH(root_, names::joaat(name), 0)); }
    int decimal(const std::string& name) { return static_cast<int>(_UNNAMED::VI_DATABINDING_ADD_DATA_FLOAT_BY_HASH(root_, static_cast<int>(names::joaat(name)), 0)); }
    int flag(const char* name) { return static_cast<int>(DATABINDING::_DATABINDING_ADD_DATA_BOOL_BY_HASH(root_, names::joaat(name), FALSE)); }

    static void write(int entry, std::optional<bool>& now, bool value) {
        if (now != value) DATABINDING::_DATABINDING_WRITE_DATA_BOOL(entry, value ? TRUE : FALSE), now = value;
    }
    static void write(int entry, std::optional<int>& now, int value) {
        if (now != value) DATABINDING::_DATABINDING_WRITE_DATA_INT(entry, value), now = value;
    }
    static void write(int entry, std::optional<float>& now, float value) {
        if (now != value) DATABINDING::_DATABINDING_WRITE_DATA_FLOAT(entry, value), now = value;
    }

    // A text on the screen changes only when its label does, so each has two and takes turns.
    void say(int slot, const std::string& words) {
        std::optional<std::string>& now = wordsNow_[at(slot)];
        if (now == words) return;
        const int turn = 1 - turnNow_[at(slot)];
        const std::string label = std::string("larprydeme_") + pages::kTextNames[slot] + "_" + std::to_string(turn);
        if (!textLabelSet(names::joaat(label), words.empty() ? " " : words.c_str())) return;
        DATABINDING::_DATABINDING_WRITE_DATA_INT(turns_[at(slot)], turn);
        turnNow_[at(slot)] = turn;
        now = words;
    }

    int root_ = 0, tileFocused_ = 0;
    std::array<int, pages::kTextCount> turns_{}, turnNow_{};
    std::array<std::optional<std::string>, pages::kTextCount> wordsNow_;
    std::array<int, pages::kNumberCount> numbers_{};
    std::array<int, pages::kSwitchCount> switches_{};
    std::array<std::optional<bool>, pages::kSwitchCount> switchNow_;
    std::array<int, pages::kSizeCount> sizes_{};
    std::array<std::optional<float>, pages::kSizeCount> sizeNow_;
    std::array<int, pages::kPlaceCount> across_{}, down_{};
    std::array<std::optional<float>, pages::kPlaceCount> acrossNow_, downNow_;
    std::optional<int> focusNow_, choiceFocusNow_, pageNow_;
    std::optional<bool> tileFocusedNow_;
};
