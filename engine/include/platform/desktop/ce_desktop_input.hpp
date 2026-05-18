#pragma once
#include "platform/ce_input.hpp"
#include <SDL3/SDL.h>

namespace ce::platform
{
    class DesktopInput final : public Input
    {
    public:
        DesktopInput();
        ~DesktopInput() = default;

        void processEvents(bool& isRunning) override;
        void update(float dt) override;

    private:
        Key translateKey(SDL_Scancode code) const;
        SDL_Scancode toScancode(Key key) const;

        std::unordered_map<Key, SDL_Scancode> m_keyToScancode;
    };
}