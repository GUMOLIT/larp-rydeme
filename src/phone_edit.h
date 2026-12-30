// The two layouts of the phone that need a word about our app, edited as the game reads them. A stock file, or one that
// another mod (Hotbox, say) has edited already, comes in; nothing is written to disk. The app itself takes the place of two
// cards of the game's own RydeMe app that nothing in the game refers to, so the passengers' app stays as it is.
#pragma once
#include <algorithm>
#include <string_view>

#include "layout.h"

namespace phone_edit {

using layout::Tokens;

inline constexpr char kFlowName[] = "phone/app_taxi/controls/list_item_status_card";
inline constexpr char kScreenName[] = "phone/app_taxi/controls/list_item_ride_fare_card";
inline constexpr char kModel[] = "phone/app_weather/flow/app_weather";  // the stock app whose entries are copied
inline constexpr char kTileFocused[] = "ScriptDatastoreRoot.larprydeme.tile_focused";
inline constexpr char kAppName[] = "RydeMe Driver";

enum class File { Other, Launcher, Home, Flow, Screen };

// Cheap: it is asked for every layout the game reads.
inline File recognise(const uint8_t* bytes, size_t size) {
    if (!bytes || size < 256 || size > (1u << 20) || std::memcmp(bytes, "RBF0", 4)) return File::Other;
    const std::string_view text(reinterpret_cast<const char*>(bytes), size);
    const std::string_view head = text.substr(0, 512);
    const auto has = [](std::string_view in, std::string_view what) { return in.find(what) != std::string_view::npos; };
    if (has(head, "rage__fwuiFlowBlock")) {
        if (has(head, "phone_launcher")) return File::Launcher;
        return File::Other;
    }
    if (has(head, "rage__fwuiPrefab")) return has(head, kScreenName) ? File::Screen : has(head, kFlowName) ? File::Flow : File::Other;
    if (!has(head, "UIScreen")) return File::Other;
    if (has(text, "WPAN_AppList") && has(text, "GRD_AppName")) return File::Home;
    return File::Other;
}

// Both edits return null, or why the file was left as it was.

// The camera's link from the home screen, for a page one step further in.
inline Tokens stepBack(Tokens link) {
    Tokens up;
    layout::word(up, "Item", "^");
    for (size_t i = 0; i < link.size(); i++)
        if (layout::isElement(link[i], "pathElements")) return layout::insert(link, i + 1, up), link;
    return {};
}

inline bool addLink(Tokens& state, const Tokens& link) {
    const size_t map = layout::child(state, 0, "LinkMap");
    if (!map || link.empty()) return false;
    layout::insert(state, map + 1, link);
    return true;
}

// A resource, a link from the home screen and a state for the app's flow, each a copy of the weather app's.
inline const char* editLauncher(Tokens& t) {
    for (const layout::Token& token : t)
        if (token.type == layout::kData && !std::strcmp(token.value.c_str(), kFlowName)) return "another mod uses our place in it already";
    size_t resource = 0, link = 0, state = 0, camera = 0;
    int resources = 0, links = 0, states = 0;
    for (size_t i = 0; i < t.size(); i++) {
        if (!layout::isElement(t[i], "Item")) continue;
        const std::string id = layout::wordAt(t, layout::child(t, i, "ID"));
        if (layout::wordAt(t, layout::child(t, i, "Name")) == kModel) resource = i, resources++;
        if (id == "app_weather") state = i, states++;
        if (id == "app_homescreen_view") {
            const size_t map = layout::child(t, i, "LinkMap");
            for (size_t k = map ? map + 1 : t.size(); k < t.size() && t[k].type != layout::kClose; k = layout::past(t, k))
                if (t[k + 1].type == layout::kString && t[k + 1].value == "to_app_weather") link = k, links++;
                else if (t[k + 1].type == layout::kString && t[k + 1].value == "to_app_camera") camera = k;
        }
    }
    if (resources != 1 || links != 1 || states != 1 || !camera) return "the weather and camera apps are not in it as expected";

    Tokens ourResource = layout::copy(t, resource), ourLink = layout::copy(t, link), ourState = layout::copy(t, state);
    const bool renamed = layout::replaceWords(ourResource, kModel, kFlowName) == 1 &&
                         layout::replaceWords(ourLink, "to_app_weather", "to_app_rydeme") == 1 &&
                         layout::replaceWords(ourLink, "app_weather", "app_rydeme") == 1 &&
                         layout::replaceWords(ourState, kModel, kFlowName) == 1 && layout::replaceWords(ourState, "app_weather", "app_rydeme") == 1;
    if (!renamed || !addLink(ourState, stepBack(layout::copy(t, camera)))) return "the weather app's entries are not as expected";

    std::vector<std::pair<size_t, const Tokens*>> pieces{{resource, &ourResource}, {link, &ourLink}, {state, &ourState}};
    std::sort(pieces.begin(), pieces.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    for (const auto& [at, piece] : pieces) layout::insert(t, at, *piece);
    return nullptr;
}

inline Tokens openHotkey() {
    using namespace layout;
    Tokens v{layout::open("Item", 1), attribute("type", "uiScreenHotkeyBehavior")};
    word(v, "Name", "rydemeOpen");
    v.push_back(open("FlowOp")), word(v, "Link", "to_app_rydeme"), v.push_back(close());
    word(v, "HintText", "IB_SELECT");
    v.push_back({kFalse, "HintVisible", {}});
    word(v, "Message", "rage__fwuiInputMessageAccept");
    v.push_back(close());
    return v;
}

inline Tokens binding(const char* member, const char* source) {
    using namespace layout;
    Tokens v{open("Item"), open("MemberPath")};
    word(v, "PathType", "PATH_LOCAL"), word(v, "Path", member);
    add(v, {close(), open("BindingSetup")});
    word(v, "PathType", "PATH_ABSOLUTE"), word(v, "Path", source);
    add(v, {close(), close()});
    return v;
}

// A second Accept that opens our app while our tile has the focus, and our name in the pill below the tiles.
inline const char* editHome(Tokens& t) {
    using namespace layout;
    const size_t screen = static_cast<size_t>(std::find_if(t.begin(), t.end(), [](const Token& k) { return isElement(k, "UIScreen"); }) - t.begin());
    if (screen == t.size()) return "it has no screen";
    const size_t set = child(t, screen, "BehaviorSet"), behaviors = set ? child(t, set, "Behaviors") : 0;
    const size_t bindings = child(t, screen, "BindingSet"), requests = bindings ? child(t, bindings, "LinkRequests") : 0;
    size_t pill = 0;
    int pills = 0;
    for (size_t i = screen; i < t.size(); i++)
        if (isElement(t[i], "Item") && wordAt(t, child(t, i, "Name")) == "GRD_AppName") pill = i, pills++;
    if (!behaviors || !requests || pills != 1) return "the home screen is not as expected";

    Tokens ours = copy(t, pill);
    if (replaceWords(ours, "UiHomeScreenApp._showAppName", kTileFocused) != 1 || replaceWords(ours, "GRD_AppName", "GRD_RydeMeName") != 1)
        return "the app's name pill is not as expected";
    replaceWords(ours, "RECT_AppNameBG", "RECT_RydeMeNameBG");
    for (size_t i = 0; i < ours.size(); i++) {
        if (!isElement(ours[i], "Item") || wordAt(ours, child(ours, i, "Name")) != "TXT_AppName") continue;
        const size_t name = child(ours, i, "Name"), bound = child(ours, i, "BindingSet");
        Tokens words;
        word(words, "RawText", kAppName);
        insert(ours, past(ours, name), words);
        if (bound) ours.erase(ours.begin() + static_cast<std::ptrdiff_t>(bound), ours.begin() + static_cast<std::ptrdiff_t>(past(ours, bound)));
        break;
    }
    if (replaceWords(ours, "TXT_AppName", "TXT_RydeMeName") != 1) return "the app's name is not as expected";

    insert(t, past(t, pill), ours);
    const size_t firstRequest = requests + 1, endOfBehaviors = past(t, behaviors) - 1;
    const Tokens request = binding("BehaviorSet.Behaviors.rydemeOpen.Enabled", kTileFocused);
    if (firstRequest > endOfBehaviors) insert(t, firstRequest, request), insert(t, endOfBehaviors, openHotkey());
    else insert(t, endOfBehaviors, openHotkey()), insert(t, firstRequest, request);
    return nullptr;
}

}  // namespace phone_edit
