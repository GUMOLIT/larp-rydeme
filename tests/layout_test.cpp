// The edits need the game's own layouts, which are not in this repository: DASHER_STOCK is a folder with them, as
// `vicerpf extract` writes it. Without it those tests are skipped, and say so.
#include <cstdlib>
#include <fstream>
#include <iterator>

#include "../build/pages_data.h"
#include "../src/phone_edit.h"
#include "../src/stream_name.h"
#include "check.h"

using namespace layout;

namespace {
Bytes stock(const char* name) {
    const char* folder = std::getenv("DASHER_STOCK");
    if (!folder) return {};
    std::ifstream file(std::string(folder) + "/" + name, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), {}};
}
constexpr char kLauncher[] = "9645f8a2a96c09f2.zmt", kHome[] = "phone/app_homescreen/screens/homescreen_main.zmt";
constexpr char kSandboxFlow[] = "0861b947236de705.zmt", kSandboxScreen[] = "phone/app_sandbox/controls/list_item_labeled_button.zmt";

Tokens parsed(const Bytes& bytes) {
    Tokens t;
    CHECK(read(bytes.data(), bytes.size(), t));
    return t;
}
int count(const Tokens& t, const std::string& text) {
    Tokens copy = t;
    return replaceWords(copy, text, "x");
}
bool skipped() {
    if (std::getenv("DASHER_STOCK")) return false;
    std::printf("  skipped: DASHER_STOCK is not set\n");
    return true;
}
}  // namespace

TEST("our own layouts read back and come out the same") {
    for (const auto& [bytes, size] : {std::pair{pages::kScreen, sizeof(pages::kScreen)}, {pages::kFlow, sizeof(pages::kFlow)}}) {
        const Bytes in(bytes, bytes + size);
        CHECK(write(parsed(in)) == in);
    }
}

TEST("a cut file is refused") {
    Tokens t;
    CHECK(!read(pages::kFlow, sizeof(pages::kFlow) - 3, t) && !read(pages::kFlow, 2, t));
}

TEST("each file is known for what it is") {
    using phone_edit::File, phone_edit::recognise;
    CHECK(recognise(pages::kFlow, sizeof(pages::kFlow)) == File::Flow);
    CHECK(recognise(pages::kScreen, 100) == File::Other && recognise(nullptr, 5000) == File::Other);
    if (skipped()) return;
    for (const auto& [name, file] : {std::pair{kLauncher, File::Launcher}, {kHome, File::Home}, {kSandboxFlow, File::Flow}, {kSandboxScreen, File::Screen},
                                     {"phone/app_taxi/flow/app_taxi.zmt", File::Other}, {"phone/app_taxi/screens/app_taxi_main.zmt", File::Other}}) {
        const Bytes bytes = stock(name);
        CHECK(!bytes.empty() && recognise(bytes.data(), bytes.size()) == file);
    }
}

TEST("the launcher learns our app and keeps the others") {
    if (skipped()) return;
    const Tokens before = parsed(stock(kLauncher));
    Tokens after = before;
    CHECK(phone_edit::editLauncher(after) == nullptr);
    CHECK(count(after, phone_edit::kFlowName) == 2 && count(after, "to_app_dasher") == 1 && count(after, "app_dasher") == 2);
    for (const char* kept : {"to_app_weather", "app_weather", "phone/app_weather/flow/app_weather", "exit_app"})
        CHECK(count(after, kept) == count(before, kept) + (std::string(kept) == "exit_app"));
    CHECK(parsed(write(after)).size() == after.size());
    CHECK(phone_edit::editLauncher(after) != nullptr);  // the sandbox app is taken now
}

TEST("the home screen opens our app from our tile only") {
    if (skipped()) return;
    const Tokens before = parsed(stock(kHome));
    Tokens after = before;
    CHECK(phone_edit::editHome(after) == nullptr);
    CHECK(count(after, "dasherOpen") == 1 && count(after, "to_app_dasher") == 1 && count(after, phone_edit::kTileFocused) == 2);
    CHECK(count(after, phone_edit::kAppName) == 1 && count(after, "GRD_AppName") == 1 && count(after, "TXT_AppName") == 1);
    CHECK(count(after, "UiHomeScreenApp._appHomeScreenFocusedAppLabel") == count(before, "UiHomeScreenApp._appHomeScreenFocusedAppLabel"));
    CHECK(parsed(write(after)).size() == after.size());
}

TEST("a layout that is not as expected stays as it was") {
    Tokens t = parsed(Bytes(pages::kFlow, pages::kFlow + sizeof(pages::kFlow)));
    t.erase(t.begin() + 1, t.end() - 1);
    CHECK(phone_edit::editLauncher(t) != nullptr && phone_edit::editHome(t) != nullptr);
}

TEST("the name of a place in memory is taken apart and put together") {
    MemoryName name;
    CHECK(MemoryName::parse("memory:$00000001D3A0,1234,0:homescreen_main.zmt", name));
    CHECK(name.bytes == reinterpret_cast<const uint8_t*>(0x1D3A0) && name.size == 1234 && name.rest == "0:homescreen_main.zmt");
    MemoryName again;
    CHECK(MemoryName::parse(name.text().c_str(), again) && again.bytes == name.bytes && again.size == name.size && again.rest == name.rest);
    for (const char* bad : {"", "common:/data/x", "memory:$", "memory:$zz,1,0:a", "memory:$10,0,0:a", "memory:$10"}) CHECK(!MemoryName::parse(bad, name));
    CHECK(!MemoryName::parse(nullptr, name));
}

int main() { return runTests(); }
