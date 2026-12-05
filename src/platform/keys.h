// The player's keys in the original's own codes (docs/window.md, "The keys"). SDL's key codes only:
// no window, so the tests can ask it.
#pragma once

#include <SDL3/SDL_keycode.h>

namespace chr::platform {

// Stands in for BTECH.EXE 287f:0b8a, the program's one keyboard read (BIOS int 16h function 0):
// a key's character, or minus its scan code for a key that has none (game/movement.h, key::).
// `walking`: the town's main loop waits for the key (Town::at_main_loop). 0 for a key the game
// has no use for.
int game_key(SDL_Keycode key, SDL_Keymod mod, bool walking);

}  // namespace chr::platform
