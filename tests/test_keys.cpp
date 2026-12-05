// The player's keys in the original's codes (platform/keys.h), and a number typed with them at
// ComStar's "how much" (the number field, 1d43:0cde), played as the window's loop plays it: each
// key through game_key, then the sitting.

#include <memory>
#include <string>
#include <vector>

#include "formats/game_files.h"
#include "formats/game_source.h"
#include "formats/import.h"
#include "formats/mtp.h"
#include "formats/rules.h"
#include "formats/tables.h"
#include "game/movement.h"
#include "game/text_provider.h"
#include "game/town.h"
#include "platform/keys.h"
#include "platform/save_files.h"
#include "platform/sitting.h"
#include "save_disk.h"
#include "test.h"

using namespace chr;
using platform::game_key;
namespace key = game::key;

namespace {

constexpr SDL_Keymod kNum = SDL_KMOD_NUM, kOff = SDL_KMOD_NONE;

}  // namespace

TEST(number_row_gives_digits) {
    const SDL_Keycode row[] = {SDLK_0, SDLK_1, SDLK_2, SDLK_3, SDLK_4, SDLK_5, SDLK_6, SDLK_7, SDLK_8, SDLK_9};
    for (int d = 0; d < 10; ++d)
        for (const bool walking : {false, true}) {
            CHECK(game_key(row[d], kOff, walking) == '0' + d);
            CHECK(game_key(row[d], kNum, walking) == '0' + d);
            CHECK(game_key(row[d], SDL_KMOD_LSHIFT, walking) == '0' + d);
        }
}

TEST(keypad_follows_num_lock_except_walking) {
    struct Pad {
        SDL_Keycode key;
        char digit;
        int arrow;
    };
    const Pad pad[] = {{SDLK_KP_0, '0', 0},           {SDLK_KP_1, '1', key::kEnd},    {SDLK_KP_2, '2', key::kDown},
                       {SDLK_KP_3, '3', key::kPageDown}, {SDLK_KP_4, '4', key::kLeft},   {SDLK_KP_5, '5', 0},
                       {SDLK_KP_6, '6', key::kRight},    {SDLK_KP_7, '7', key::kHome},   {SDLK_KP_8, '8', key::kUp},
                       {SDLK_KP_9, '9', key::kPageUp}};
    for (const auto& p : pad) {
        CHECK(game_key(p.key, kNum, false) == p.digit);  // Num Lock on, at a prompt or a menu: the digit
        CHECK(game_key(p.key, kOff, false) == p.arrow);  // off: the arrow
        CHECK(game_key(p.key, kNum, true) == p.arrow);   // walking: the arrow, whatever Num Lock says
        CHECK(game_key(p.key, kOff, true) == p.arrow);
        // A menu takes the digit as the arrow (2656:0d1d), so Num Lock on still moves its bar.
        if (p.arrow != 0) CHECK(game::arrow_key(game_key(p.key, kNum, false)) == p.arrow);
    }
}

TEST(other_keys) {
    CHECK(game_key(SDLK_BACKSPACE, kOff, false) == key::kBackspace);
    CHECK(game_key(SDLK_RETURN, kOff, false) == key::kEnter && game_key(SDLK_KP_ENTER, kNum, false) == key::kEnter);
    CHECK(game_key(SDLK_SPACE, kOff, true) == key::kSpace);
    CHECK(game_key(SDLK_UP, kNum, false) == key::kUp && game_key(SDLK_PAGEDOWN, kOff, true) == key::kPageDown);
    CHECK(game_key(SDLK_Y, kOff, false) == 'y' && game_key(SDLK_Y, SDL_KMOD_LSHIFT, false) == 'y');
    CHECK(game_key(SDLK_F5, kOff, false) == 0);
}

// The player's report (12-05): no key typed a number for buying stock. Here the keypad walks to
// ComStar with Num Lock on, and the stock is bought with the number row and the keypad.
TEST(buying_stock_with_typed_digits) {
    const auto dir = chrtest::game_dir();
    if (dir.empty() || !chrtest::tables()) return chrtest::skip("no game folder (set CHR_GAME_DIR)");
    const auto data = chrtest::imported_data_dir();
    const auto rules = formats::read_rules(data);
    const auto source = std::make_shared<const formats::DosGameSource>(dir);
    const auto map = formats::decode_mtp(*source->map(1));
    const auto imported = game::TextTable::load(formats::imported_text_path(data));
    const game::MapText map_text(map, 1);
    const game::LayeredText texts(std::vector<const game::TextProvider*>{&imported, &map_text});
    chrtest::Disk disk;
    platform::SaveJournal journal(disk);
    platform::Sitting sitting(
        [&] {
            auto town = std::make_unique<game::Town>(map, 1, game::new_game_position(), texts, *chrtest::tables());
            town->set_source(source);
            town->set_saves(&journal);
            town->set_rules(&rules);
            town->draw_panel(true);
            town->poke_cbills(20000);
            return town;
        },
        journal);
    sitting.play();
    // As the window's loop: the key read with the Town's state at the time, then given to it.
    std::vector<int> walked, typed;
    const auto press = [&](SDL_Keycode k, SDL_Keymod mod, std::vector<int>* seen = nullptr) {
        const int code = game_key(k, mod, sitting.town()->at_main_loop());
        if (seen) seen->push_back(code);
        if (code != 0) sitting.key(code);
    };
    const auto times = [&](int n, SDL_Keycode k) {
        for (int i = 0; i < n; ++i) press(k, kNum, &walked);
    };
    // The rig's way to the door (tools/reference/check.py, comstar_door), all on the keypad.
    times(1, SDLK_KP_4), times(1, SDLK_KP_6), times(1, SDLK_KP_8), times(12, SDLK_KP_6), times(2, SDLK_KP_8);
    times(20, SDLK_KP_6), times(2, SDLK_KP_8), times(1, SDLK_KP_6);
    CHECK(walked.size() == 40 && walked[0] == key::kLeft && walked[2] == key::kUp && walked.back() == key::kRight);
    press(SDLK_Y, kOff);  // in
    for (int i = 0; i < 5; ++i) press(SDLK_RETURN, kOff);  // the terminal, the account, change, invest, the first
    CHECK(!sitting.town()->at_main_loop());
    const auto before = sitting.town()->money();
    CHECK(before.cbills == 20000 && before.invested[0] == 0);
    // "1" on the number row, "2" on the keypad, Backspace, "5" on the row, "0" on the keypad: 150. A keypad
    // key with Num Lock off is an arrow, which the field ignores.
    press(SDLK_1, kOff, &typed);
    press(SDLK_KP_2, kNum, &typed);
    press(SDLK_BACKSPACE, kOff, &typed);
    press(SDLK_5, kNum, &typed);
    press(SDLK_KP_7, kOff, &typed);
    press(SDLK_KP_0, kNum, &typed);
    CHECK((typed == std::vector<int>{'1', '2', key::kBackspace, '5', key::kHome, '0'}));
    CHECK(sitting.town()->money().invested[0] == 0);  // not until Enter
    press(SDLK_RETURN, kOff);
    const auto& after = sitting.town()->money();
    CHECK(after.invested[0] == 150 && after.cbills == 20000 - 150);
    CHECK(after.invested[1] == 0 && after.invested[2] == 0);
}
