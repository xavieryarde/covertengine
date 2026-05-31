#include "platform/ce_input.hpp"

#if defined(CE_PLATFORM_DESKTOP)
#include <platform/desktop/ce_desktop_input.hpp>
#endif

namespace ce::platform
{
    /**
     * @brief Factory function for creating an Input instance.
     * @return A unique pointer to the Input instance.
     */
    [[nodiscard]] std::unique_ptr<Input> createInput()
    {
    #if defined(CE_PLATFORM_DESKTOP)
        return std::make_unique<DesktopInput>();
    #else
        return nullptr;
    #endif
    }
}