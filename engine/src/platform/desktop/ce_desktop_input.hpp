#pragma once
#include "platform/ce_input.hpp"
#include "platform/ce_platform_utils.hpp"
#include <SDL3/SDL.h>

namespace ce::platform
{
    class DesktopInput final : public Input
    {
    public:
        DesktopInput() = default;
        ~DesktopInput() = default;

        void update(float dt) override;
    };
}