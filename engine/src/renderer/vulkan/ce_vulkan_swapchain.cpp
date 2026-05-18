#include <renderer/vulkan/ce_vulkan_swapchain.hpp>

namespace ce::renderer
{
	VulkanSwapchain::VulkanSwapchain() 
		: _window{ nullptr }
		, _surface{ nullptr }
		, _physicalDevice{ nullptr }
		, _logicalDevice{ nullptr }
		, _swapChain{ nullptr }
		, _swapChainImages{}
		, _swapChainSurfaceFormat{}
		, _swapChainExtent{}
		, _swapChainImageViews{}
	{
		CE_LOG_DEBUG("Vulkan swapchain constructor called");
	}

	VulkanSwapchain::~VulkanSwapchain() 
	{
		CE_LOG_DEBUG("Vulkan swapchain destructor called");
	}

	void VulkanSwapchain::init(SDL_Window* window, const vk::raii::PhysicalDevice& physicalDevice, const vk::raii::Device& logicalDevice, const vk::raii::SurfaceKHR& surface)
	{
		CE_LOG_INFO("Creating Vulkan swapchain");
		_window = window;
		_physicalDevice = &physicalDevice;
		_logicalDevice = &logicalDevice;
		_surface = &surface;
		createSwapChain();
		createImageViews();
	}

	void VulkanSwapchain::cleanupSwapChain()
	{
		_swapChainImageViews.clear();
		_swapChain = nullptr;
	}

	void VulkanSwapchain::createSwapChain()
	{
		auto surfaceCapabilities = _physicalDevice->getSurfaceCapabilitiesKHR(*_surface);
		_swapChainExtent = chooseSwapExtent(surfaceCapabilities);
		_swapChainSurfaceFormat = chooseSwapSurfaceFormat(_physicalDevice->getSurfaceFormatsKHR(*_surface));
		vk::SwapchainCreateInfoKHR swapChainCreateInfo{};
		swapChainCreateInfo.surface = *_surface;
		swapChainCreateInfo.minImageCount = chooseSwapMinImageCount(surfaceCapabilities);
		swapChainCreateInfo.imageFormat = _swapChainSurfaceFormat.format;
		swapChainCreateInfo.imageColorSpace = _swapChainSurfaceFormat.colorSpace;
		swapChainCreateInfo.imageExtent = _swapChainExtent;
		swapChainCreateInfo.imageArrayLayers = 1;
		swapChainCreateInfo.imageUsage = vk::ImageUsageFlagBits::eColorAttachment;
		swapChainCreateInfo.imageSharingMode = vk::SharingMode::eExclusive;
		swapChainCreateInfo.preTransform = surfaceCapabilities.currentTransform;
		swapChainCreateInfo.compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque;
		swapChainCreateInfo.presentMode = chooseSwapPresentMode(_physicalDevice->getSurfacePresentModesKHR(*_surface));
		swapChainCreateInfo.clipped = true;

		_swapChain = vk::raii::SwapchainKHR(*_logicalDevice, swapChainCreateInfo);
		_swapChainImages = _swapChain.getImages();
	}

	void VulkanSwapchain::recreateSwapChain()
	{
		CE_LOG_INFO("Recreating Vulkan swapchain");

		int width = 0, height = 0;
		SDL_GetWindowSizeInPixels(_window, &width, &height);
		while (width == 0 || height == 0)
		{
			SDL_GetWindowSizeInPixels(_window, &width, &height);
			SDL_WaitEvent(NULL);
		}

		_logicalDevice->waitIdle();

		cleanupSwapChain();
		createSwapChain();
		createImageViews();
	}

	void VulkanSwapchain::createImageViews() {
		assert(_swapChainImageViews.empty());

		vk::ImageViewCreateInfo imageViewCreateInfo{};
		imageViewCreateInfo.viewType = vk::ImageViewType::e2D;
		imageViewCreateInfo.format = _swapChainSurfaceFormat.format;
		imageViewCreateInfo.subresourceRange = { vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1 };

		for (auto image : _swapChainImages)
		{
			imageViewCreateInfo.image = image;
			_swapChainImageViews.emplace_back(*_logicalDevice, imageViewCreateInfo);
		}
	}

	uint32_t VulkanSwapchain::chooseSwapMinImageCount(vk::SurfaceCapabilitiesKHR const& surfaceCapabilities)
	{
		auto minImageCount = std::max(3u, surfaceCapabilities.minImageCount);
		if ((0 < surfaceCapabilities.maxImageCount) && (surfaceCapabilities.maxImageCount < minImageCount)) {
			minImageCount = surfaceCapabilities.maxImageCount;
		}
		return minImageCount;
	}

	vk::SurfaceFormatKHR VulkanSwapchain::chooseSwapSurfaceFormat(std::vector<vk::SurfaceFormatKHR> const& availableFormats) {
		assert(!availableFormats.empty());
		const auto formatIt = std::ranges::find_if(
			availableFormats,
			[](const auto& format) { return format.format == vk::Format::eB8G8R8A8Srgb && format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear; });
		return formatIt != availableFormats.end() ? *formatIt : availableFormats[0];
	}

	vk::PresentModeKHR VulkanSwapchain::chooseSwapPresentMode(const std::vector<vk::PresentModeKHR>& availablePresentModes) {
		assert(std::ranges::any_of(availablePresentModes, [](auto presentMode) { return presentMode == vk::PresentModeKHR::eFifo; }));
		return std::ranges::any_of(availablePresentModes,
			[](const vk::PresentModeKHR value) { return vk::PresentModeKHR::eMailbox == value; }) ? vk::PresentModeKHR::eMailbox : vk::PresentModeKHR::eFifo;
	}

	vk::Extent2D VulkanSwapchain::chooseSwapExtent(const vk::SurfaceCapabilitiesKHR& capabilities) {
		if (capabilities.currentExtent.width != 0xFFFFFFFF) {
			return capabilities.currentExtent;
		}
		int width, height;
		SDL_GetWindowSizeInPixels(_window, &width, &height);

		return {
			std::clamp<uint32_t>(width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width),
			std::clamp<uint32_t>(height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height)
		};
	}
}