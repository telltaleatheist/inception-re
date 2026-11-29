// What a start without a console tells the player (platform/sdl_setup.h). No box is shown: the
// tests put their own in its place.

#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "platform/sdl_setup.h"
#include "test.h"

using namespace chr;
namespace fs = std::filesystem;

namespace {

// The boxes shown while one of these is there.
struct Boxes {
    std::vector<std::string> shown;
    std::function<void(const std::string&)> before = platform::message_box();
    Boxes() {
        platform::message_box() = [this](const std::string& text) { shown.push_back(text); };
    }
    ~Boxes() { platform::message_box() = before; }
};

bool yes() { return true; }
bool no() { return false; }

}  // namespace

TEST(a_start_that_throws_is_told) {
    Boxes boxes;
    const auto throws = []() -> int { throw std::runtime_error("a name nothing can be made of"); };
    CHECK(platform::guarded([] { return 7; }, no, no) == 7 && boxes.shown.empty());
    CHECK(platform::guarded(throws, no, yes) == 1 && boxes.shown.empty());
    CHECK(platform::guarded(throws, no, no) == 1 && boxes.shown.size() == 1);
    CHECK(!boxes.shown.empty() && boxes.shown[0].find("a name nothing can be made of") != std::string::npos);
    CHECK(platform::guarded(throws, yes, no) == 2 && boxes.shown.size() == 2);
}

// 1.0.0's saves under the misread name are brought into the player's folder once, and told; the
// old folder is left as it was.
TEST(left_saves_are_brought_and_told_once) {
    const fs::path base = fs::path(CHR_TEST_SCRATCH) / "left";
    fs::remove_all(base);
    const std::string right = (base / "Zo\xc3\xab" / "").string(), left = (base / "Zo\xc3\x83\xc2\xab" / "").string();
    const setup::PageText page = [&](const std::string& bytes) -> std::optional<std::string> {
        return bytes == right ? left : std::optional<std::string>();
    };
    const auto read_all = [](const fs::path& p) {
        std::ifstream in(p, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    };
    const std::string save = std::string(1, '\x0c') + std::string(3912, 's');
    fs::create_directories(right);
    fs::create_directories(left);
    Boxes boxes;
    platform::tell_left_saves(right, page, false);
    CHECK(boxes.shown.empty());
    std::ofstream(fs::path(left) / "Game2", std::ios::binary) << save;
    platform::tell_left_saves(right, {}, false);  // not a Windows whose page differs
    CHECK(boxes.shown.empty() && !fs::exists(fs::path(right) / "Game2"));
    platform::tell_left_saves(right, page, false);
    CHECK(boxes.shown.size() == 1 && boxes.shown[0].find(left) != std::string::npos &&
          boxes.shown[0].find(right) != std::string::npos && boxes.shown[0].find("Copied") != std::string::npos);
    CHECK(read_all(fs::path(right) / "Game2") == save && read_all(fs::path(left) / "Game2") == save);
    platform::tell_left_saves(right, page, false);  // the player's folder has saves now: nothing more
    CHECK(boxes.shown.size() == 1);
    fs::remove(fs::path(right) / "Game2");
    std::ofstream(fs::path(right) / "settings.ini") << "x";  // set up: on stderr alone
    platform::tell_left_saves(right, page, false);
    CHECK(boxes.shown.size() == 1 && fs::exists(fs::path(right) / "Game2"));
    fs::remove_all(base);
}

// Only a player's plain start moves a loose Mac app: no words (a --setup, CHANGE, --script or --import start keeps
// them), and a player at it.
TEST(only_a_plain_start_moves_a_loose_app) {
    CHECK(platform::moves_loose_app(1, false));
    CHECK(!platform::moves_loose_app(2, false));  // --setup, --script, a folder
    CHECK(!platform::moves_loose_app(3, false));  // the menu's CHANGE: --setup --then-play
    CHECK(!platform::moves_loose_app(1, true));   // hidden, a dummy video driver, or scripted
    CHECK(!platform::moves_loose_app(0, false));
}
