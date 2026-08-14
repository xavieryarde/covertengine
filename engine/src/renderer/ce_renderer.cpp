#include "renderer/ce_renderer.hpp"
#include <utility>

#if defined(CE_GFX_VULKAN)
#include "renderer/vulkan/ce_vulkan_renderer.hpp"
#endif

namespace ce::renderer
{
    std::unique_ptr<Renderer> createRenderer(ce::platform::Window* window)
	{
	#if defined(CE_GFX_VULKAN)
		return std::make_unique<VulkanRenderer>(window);
	#else
		return nullptr;
	#endif
	}
}