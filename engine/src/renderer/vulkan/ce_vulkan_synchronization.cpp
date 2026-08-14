#include "renderer/vulkan/ce_vulkan_synchronization.hpp"
#include "ce_vulkan_context.hpp"

namespace ce::renderer
{
	VulkanSynchronization::VulkanSynchronization()
		: _ctx{}
	{
		CE_LOG_DEBUG("Vulkan synchronization constructor called");
	}
	VulkanSynchronization::~VulkanSynchronization()
	{
		CE_LOG_DEBUG("Vulkan synchronization destructor called");
	}
	void VulkanSynchronization::init(VulkanContext& ctx)
	{
		_ctx = &ctx;
		createSyncObjects();
	}
	void VulkanSynchronization::createSyncObjects()
	{
		_ctx->_presentCompleteSemaphore.clear();
		_ctx->_renderFinishedSemaphore.clear();
		_ctx->_inFlightFences.clear();

		for (size_t i = 0; i < _ctx->_swapChainImages.size(); i++) {
			_ctx->_presentCompleteSemaphore.emplace_back(_ctx->_device, vk::SemaphoreCreateInfo());
			_ctx->_renderFinishedSemaphore.emplace_back(_ctx->_device, vk::SemaphoreCreateInfo());
		}


		for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
			vk::FenceCreateInfo fenceCreateInfo{};
			fenceCreateInfo.flags = vk::FenceCreateFlagBits::eSignaled;

			_ctx->_inFlightFences.emplace_back(_ctx->_device, fenceCreateInfo);
		}
	}
}