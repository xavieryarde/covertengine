#include <renderer/vulkan/ce_vulkan_swapchain.hpp>
#include "renderer/vulkan/ce_vulkan_context.hpp"

namespace ce::renderer
{
	VulkanSwapchain::VulkanSwapchain() 
		: _ctx{ nullptr }
	{
		CE_LOG_DEBUG("Vulkan swapchain constructor called");
	}

	VulkanSwapchain::~VulkanSwapchain() 
	{
		if (_ctx)
			_ctx->_recreateSwapchain = nullptr;
		CE_LOG_DEBUG("Vulkan swapchain destructor called");
	}

	void VulkanSwapchain::init(VulkanContext& ctx)
	{
		CE_LOG_INFO("Creating Vulkan swapchain");
		_ctx = &ctx;

		_ctx->_recreateSwapchain = [this]()
			{
				recreateSwapChain();
			};

		createSwapChain();
		createImageViews();
	}

	void VulkanSwapchain::cleanupSwapChain()
	{
		_ctx->_swapChainImageViews.clear();
		_ctx->_swapChain = nullptr;
	}

	void VulkanSwapchain::createSwapChain()
	{

		SwapChainSupportDetails swapChainSupport = querySwapChainSupport(_ctx->_physicalDevice, _ctx->_surface);

		// Choose swap surface format, present mode, and extent
		vk::SurfaceFormatKHR surfaceFormat = chooseSwapSurfaceFormat(swapChainSupport.formats);
		vk::PresentModeKHR presentMode = chooseSwapPresentMode(swapChainSupport.presentModes);
		vk::Extent2D extent = chooseSwapExtent(swapChainSupport.capabilities);

		vk::SwapchainCreateInfoKHR swapChainCreateInfo{};
		swapChainCreateInfo.surface = *_ctx->_surface;
		swapChainCreateInfo.minImageCount = chooseSwapMinImageCount(swapChainSupport.capabilities);
		swapChainCreateInfo.imageFormat = surfaceFormat.format;
		swapChainCreateInfo.imageColorSpace = surfaceFormat.colorSpace;
		swapChainCreateInfo.imageExtent = extent;
		swapChainCreateInfo.imageArrayLayers = 1;
		swapChainCreateInfo.imageUsage = vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eTransferDst;
		swapChainCreateInfo.preTransform = swapChainSupport.capabilities.currentTransform;
		swapChainCreateInfo.compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque;
		swapChainCreateInfo.presentMode = presentMode;
		swapChainCreateInfo.clipped = VK_TRUE;
		swapChainCreateInfo.oldSwapchain = nullptr;

		QueueFamilyIndices indices = findQueueFamilies(_ctx->_physicalDevice, _ctx->_surface);
		std::array<uint32_t, 2> queueFamilyIndicesLoc = { indices._graphicsFamily.value(), indices._presentFamily.value() };

		// Set sharing mode
		if (indices._graphicsFamily != indices._presentFamily)
		{
			swapChainCreateInfo.imageSharingMode = vk::SharingMode::eConcurrent;
			swapChainCreateInfo.queueFamilyIndexCount = static_cast<uint32_t>(queueFamilyIndicesLoc.size());
			swapChainCreateInfo.pQueueFamilyIndices = queueFamilyIndicesLoc.data();
		}
		else
		{
			swapChainCreateInfo.imageSharingMode = vk::SharingMode::eExclusive;
			swapChainCreateInfo.queueFamilyIndexCount = 0;
			swapChainCreateInfo.pQueueFamilyIndices = nullptr;
		}

		_ctx->_swapChain = vk::raii::SwapchainKHR(_ctx->_device, swapChainCreateInfo);
		_ctx->_swapChainImages = _ctx->_swapChain.getImages();
		_ctx->_swapChainImageLayouts.assign(_ctx->_swapChainImages.size(), vk::ImageLayout::eUndefined);
		_ctx->_swapChainImageFormat = surfaceFormat.format;
		_ctx->_swapChainExtent = extent;
	}

	void VulkanSwapchain::recreateSwapChain()
	{
		CE_LOG_INFO("Recreating Vulkan swapchain");

		int width = 0, height = 0;
		_ctx->_window->getWindowSizeInPixels(&width, &height);
		while (width == 0 || height == 0)
		{
			_ctx->_window->getWindowSizeInPixels(&width, &height);
			SDL_WaitEvent(NULL);
		}

		_ctx->_device.waitIdle();

		cleanupSwapChain();
		createSwapChain();
		createImageViews();
	}

	void VulkanSwapchain::createImageViews() {

		_ctx->_swapChainImageViews.clear();
		_ctx->_swapChainImageViews.reserve(_ctx->_swapChainImages.size());

		assert(_ctx->_swapChainImageViews.empty());

		vk::ImageViewCreateInfo imageViewCreateInfo{};
		imageViewCreateInfo.viewType = vk::ImageViewType::e2D;
		imageViewCreateInfo.format = _ctx->_swapChainImageFormat;
		imageViewCreateInfo.components = { vk::ComponentSwizzle::eIdentity, vk::ComponentSwizzle::eIdentity, vk::ComponentSwizzle::eIdentity,vk::ComponentSwizzle::eIdentity };
		imageViewCreateInfo.subresourceRange = { vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1 };

		for (const auto& image : _ctx->_swapChainImages)
		{
			imageViewCreateInfo.image = image;
			_ctx->_swapChainImageViews.emplace_back(_ctx->_device, imageViewCreateInfo);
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
		_ctx->_window->getWindowSizeInPixels(&width, &height);

		vk::Extent2D actualExtent = {
		  static_cast<uint32_t>(width),
		  static_cast<uint32_t>(height)
		};

		return {
			std::clamp<uint32_t>(actualExtent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width),
			std::clamp<uint32_t>(actualExtent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height)
		};
	}
}