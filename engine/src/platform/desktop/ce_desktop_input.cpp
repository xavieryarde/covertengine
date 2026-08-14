#include "platform/desktop/ce_desktop_input.hpp"

namespace ce::platform
{

    void DesktopInput::update(float dt)
    {
        const bool* keys = SDL_GetKeyboardState(nullptr);
        for (auto& [key, fn] : m_heldMap)
        {
            SDL_Scancode sc = ce::platform::toScancode(key);
            if (sc != SDL_SCANCODE_UNKNOWN && keys[sc] && fn)
                fn(dt);
        }
    }
}