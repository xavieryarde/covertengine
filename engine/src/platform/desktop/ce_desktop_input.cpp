#include "platform/desktop/ce_desktop_input.hpp"

namespace ce::platform
{
    DesktopInput::DesktopInput()
    {
        m_keyToScancode =
        {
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
        };
    }

    void DesktopInput::processEvents(bool& isRunning)
    {
        SDL_Event e;
        SDL_zero(e);

        while (SDL_PollEvent(&e))
        {
            switch (e.type)
            {
                case SDL_EVENT_QUIT:
                    isRunning = false;
                    if (m_callbacks.onQuit) m_callbacks.onQuit();
                    break;

                case SDL_EVENT_KEY_DOWN:
                    if (!e.key.repeat)
                        onKeyDown(translateKey(e.key.scancode));
                    break;

                case SDL_EVENT_KEY_UP:
                    onKeyUp(translateKey(e.key.scancode));
                    break;

                case SDL_EVENT_WINDOW_RESIZED:
                    if (m_callbacks.onWindowResized)
                        m_callbacks.onWindowResized(e.window.data1, e.window.data2);
                    break;

                default:
                    break;
            }
        }
    }

    void DesktopInput::update(float dt)
    {
        const bool* keys = SDL_GetKeyboardState(nullptr);
        for (auto& [key, fn] : m_heldMap)
        {
            auto it = m_keyToScancode.find(key);
            if (it != m_keyToScancode.end() && keys[it->second] && fn)
                fn(dt);
        }
    }

    Key DesktopInput::translateKey(SDL_Scancode code) const
    {
        for (auto& [key, scancode] : m_keyToScancode)
            if (scancode == code) return key;
        return Key::Unknown;
    }
}