#pragma once

#include "ce/ce_logger.hpp"
#include "ce/ce_types.hpp"
#include "renderer/vulkan/ce_vulkan_utils.hpp"
#include <vulkan/vulkan_raii.hpp>
#include <vector>
#include <array>
#include <functional>

namespace ce::renderer
{
	class VulkanContext;

	class VulkanCommandPool
	{
	public:

		/**
		 * @brief Default constructor that initializes a VulkanCommandPool instance.
		 */
		VulkanCommandPool();

		/**
		 * @brief Destroys the VulkanCommandPool object and cleans up resources.
		 */
		~VulkanCommandPool();

		// Delete copy and move constructors and assignment operators to prevent copying or moving
		VulkanCommandPool(const VulkanCommandPool&) = delete;
		VulkanCommandPool& operator=(const VulkanCommandPool&) = delete;
		VulkanCommandPool(VulkanCommandPool&&) = delete;
		VulkanCommandPool& operator=(VulkanCommandPool&&) = delete;

		/**
		 * @brief Initializes the Vulkan command pool.
		 * @param ctx The Vulkan context.
		 */
		void init(VulkanContext& ctx);

		/**
		 * @brief Records commands into a command buffer for the specified image index.
		 * @param imageIndex The index of the image (for example, a swapchain image) for which to record the command buffer.
		 */
		void recordCommandBuffer(uint32_t imageIndex);

		/**
		 * @brief Records commands for multiple objects into a command buffer.
		 * @param imageIndex The swapchain image index.
		 * @param objects Vector of objects to draw, each with its own pipeline and buffers.
		 */
		void recordMultiObjectCommandBuffer(uint32_t imageIndex, const std::vector<DrawObjectData>& objects);

		/**
		 * @brief Creates a command buffer.
		 */
		void createCommandBuffer();

	private:

		/**
		 * @brief Creates a command pool.
		 */
		void createCommandPool();

		/**
		 * @brief Transitions an image's layout for synchronization during rendering operations.
		 *
		 * This function performs a memory barrier to safely transition an image from one layout
		 * to another, ensuring proper synchronization between pipeline stages.
		 *
		 * @param image The Vulkan image whose layout will be transitioned.
		 * @param old_layout The current layout of the image before the transition.
		 * @param new_layout The target layout for the image after the transition.
		 * @param src_access_mask Memory access types that must complete before the transition (source synchronization).
		 * @param dst_access_mask Memory access types that will be available after the transition (destination synchronization).
		 * @param src_stage_mask Pipeline stages that must complete before the transition.
		 * @param dst_stage_mask Pipeline stages that will wait for the transition to complete.
		 * @param image_aspect_flags Specifies which aspects of the image are affected (e.g., color, depth, stencil).
		 */
		void transition_image_layout(
			vk::Image image,
			vk::ImageLayout old_layout,
			vk::ImageLayout new_layout,
			vk::AccessFlags2 src_access_mask,
			vk::AccessFlags2 dst_access_mask,
			vk::PipelineStageFlags2 src_stage_mask,
			vk::PipelineStageFlags2 dst_stage_mask,
			vk::ImageAspectFlags image_aspect_flags
		);

	private:

		VulkanContext* _ctx;

	};
}