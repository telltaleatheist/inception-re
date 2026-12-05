#include "platform/keys.h"

#include "game/movement.h"

namespace chr::platform {

int game_key(SDL_Keycode key, SDL_Keymod mod, bool walking) {
    namespace k = game::key;
    // The keypad, as under DOS: with Num Lock on the BIOS gave its digits ('8', which the menus,
    // the fights and the overhead map take as arrows through 2656:0d1d, and the number field
    // 1d43:0cde as a digit); with it off, the arrows and Home, PgUp, End and PgDn (5 and 0 give
    // nothing the game uses). One change: at the town's main loop the keypad is always the
    // arrows. A digit there is only a step on the spot (1000:218f), Num Lock is on at many
    // Windows starts, and many keyboards report it wrongly or not at all (SDL starts it off on a
    // Mac, where only the keypad's Clear turns it on). So the keypad walks whatever the light
    // says, and types digits at a prompt once Num Lock is on. The number row always types them.
    const bool digits = (mod & SDL_KMOD_NUM) != 0 && !walking;
    const auto pad = [digits](char digit, int arrow) { return digits ? int(digit) : arrow; };
    switch (key) {
    case SDLK_UP: return k::kUp;
    case SDLK_DOWN: return k::kDown;
    case SDLK_LEFT: return k::kLeft;
    case SDLK_RIGHT: return k::kRight;
    case SDLK_HOME: return k::kHome;
    case SDLK_PAGEUP: return k::kPageUp;
    case SDLK_END: return k::kEnd;
    case SDLK_PAGEDOWN: return k::kPageDown;
    case SDLK_KP_8: return pad('8', k::kUp);
    case SDLK_KP_2: return pad('2', k::kDown);
    case SDLK_KP_4: return pad('4', k::kLeft);
    case SDLK_KP_6: return pad('6', k::kRight);
    case SDLK_KP_7: return pad('7', k::kHome);
    case SDLK_KP_9: return pad('9', k::kPageUp);
    case SDLK_KP_1: return pad('1', k::kEnd);
    case SDLK_KP_3: return pad('3', k::kPageDown);
    case SDLK_KP_5: return pad('5', 0);
    case SDLK_KP_0: return pad('0', 0);
    case SDLK_RETURN: case SDLK_KP_ENTER: return k::kEnter;
    case SDLK_SPACE: return k::kSpace;
    case SDLK_BACKSPACE: return k::kBackspace;  // the number field takes the last digit off
    default: break;
    }
    // The number row: always its digits (on a French layout too: SDL gives the digit's key code).
    if (key >= SDLK_0 && key <= SDLK_9) return int('0' + (key - SDLK_0));
    if (key >= SDLK_A && key <= SDLK_Z) return int('a' + (key - SDLK_A));
    return 0;
}

}  // namespace chr::platform
