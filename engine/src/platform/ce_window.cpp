#include "platform/ce_window.hpp"

#if defined(CE_PLATFORM_DESKTOP)
#include "platform/desktop/ce_desktop_window.hpp"
#endif

namespace ce::platform
{
    std::unique_ptr<Window> createWindow()
    {
    #if defined(CE_PLATFORM_DESKTOP)
        return std::make_unique<DesktopWindow>();
    #else
        return nullptr;
    #endif
    }
}