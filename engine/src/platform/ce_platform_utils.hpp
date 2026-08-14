#pragma once

#include <SDL3/SDL.h>
#include <array>
#include "ce/ce_types.hpp" 

namespace ce::platform
{
    struct KeyMapping { Key key; SDL_Scancode scancode; };

    inline constexpr std::array<KeyMapping, 13> kKeyMap =
    { {
        { Key::W,          SDL_SCANCODE_W      },
        { Key::A,          SDL_SCANCODE_A      },
        { Key::S,          SDL_SCANCODE_S      },
        { Key::D,          SDL_SCANCODE_D      },
        { Key::Up,         SDL_SCANCODE_UP     },
        { Key::Down,       SDL_SCANCODE_DOWN   },
        { Key::Left,       SDL_SCANCODE_LEFT   },
        { Key::Right,      SDL_SCANCODE_RIGHT  },
        { Key::Space,      SDL_SCANCODE_SPACE  },
        { Key::Escape,     SDL_SCANCODE_ESCAPE },
        { Key::Return,     SDL_SCANCODE_RETURN },
        { Key::LeftShift,  SDL_SCANCODE_LSHIFT },
        { Key::LeftCtrl,   SDL_SCANCODE_LCTRL  },
    } };

    inline static SDL_Scancode toScancode(Key key)
    {
        for (auto& m : kKeyMap)
            if (m.key == key) return m.scancode;
        return SDL_SCANCODE_UNKNOWN;
    }

    inline static Key toKey(SDL_Scancode code)
    {
        for (auto& m : kKeyMap)
            if (m.scancode == code) return m.key;
        return Key::Unknown;
    }
}