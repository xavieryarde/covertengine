#pragma once

#include "ce/ce_logger.hpp"
#include "ce/ce_types.hpp"
#include <vulkan/vulkan_raii.hpp>

namespace ce::renderer
{
	class VulkanContext;

	class VulkanSynchronization
	{
	public:

		/**
		 * @brief Default constructor that initializes a VulkanSynchronization instance.
		 */
		VulkanSynchronization();

		/**
		 * @brief Destroys the VulkanSynchronization object and cleans up resources.
		 */
		~VulkanSynchronization();

		// Delete copy and move constructors and assignment operators to prevent copying or moving
		VulkanSynchronization(const VulkanSynchronization&) = delete;
		VulkanSynchronization& operator=(const VulkanSynchronization&) = delete;
		VulkanSynchronization(VulkanSynchronization&&) = delete;
		VulkanSynchronization& operator=(VulkanSynchronization&&) = delete;

		/**
		 * @brief Initializes the Vulkan synchronization.
		 * @param ctx The Vulkan context.
		 */
		void init(VulkanContext& ctx);

	private:

		/**
		 * @brief Creates synchronization objects (semaphores and fences).
		 */
		void createSyncObjects();

	private:

		VulkanContext* _ctx;
	};
}