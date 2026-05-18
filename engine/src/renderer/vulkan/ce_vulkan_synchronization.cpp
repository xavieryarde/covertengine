#include <renderer/vulkan/ce_vulkan_synchronization.hpp>

namespace ce::renderer
{
	VulkanSynchronization::VulkanSynchronization()
		: _logicalDevice{ nullptr }
		, _swapChainImages{}
		, _presentCompleteSemaphore{}
		, _renderFinishedSemaphore{}
		, _inFlightFences{}
	{
		CE_LOG_DEBUG("Vulkan synchronization constructor called");
	}
	VulkanSynchronization::~VulkanSynchronization()
	{
		CE_LOG_DEBUG("Vulkan synchronization destructor called");
	}
	void VulkanSynchronization::init(const vk::raii::Device& logicalDevice, const std::vector<vk::Image>& swapChainImages)
	{
		_logicalDevice = &logicalDevice;
		_swapChainImages = &swapChainImages;
		createSyncObjects();
	}
	void VulkanSynchronization::createSyncObjects()
	{
		_presentCompleteSemaphore.clear();
		_renderFinishedSemaphore.clear();
		_inFlightFences.clear();

		for (size_t i = 0; i < _swapChainImages->size(); i++) {
			_presentCompleteSemaphore.emplace_back(*_logicalDevice, vk::SemaphoreCreateInfo());
			_renderFinishedSemaphore.emplace_back(*_logicalDevice, vk::SemaphoreCreateInfo());
		}


		for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
			vk::FenceCreateInfo fenceCreateInfo{};
			fenceCreateInfo.flags = vk::FenceCreateFlagBits::eSignaled;

			_inFlightFences.emplace_back(*_logicalDevice, fenceCreateInfo);
		}
	}
}