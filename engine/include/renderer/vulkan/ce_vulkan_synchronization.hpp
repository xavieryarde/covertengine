#pragma once

#include "core/ce_logger.hpp"
#include "core/ce_shared.hpp"
#include <vulkan/vulkan_raii.hpp>

namespace ce::renderer
{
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
		 * @brief Initializes synchronization primitives.
		 * @param logicalDevice Reference to a Vulkan logical device.
		 * @param swapChainImages Vector of Vulkan images representing the swapchain images.
		 */
		void init(const vk::raii::Device& logicalDevice, const std::vector<vk::Image>& swapChainImages);

		/**
		 * @brief Returns a const reference to the vector of semaphores that signals presentation completion.
		 * @return A const reference to the internal vector of vk::raii::Semaphore objects used to indicate that presentation is complete.
		 */
		inline const std::vector<vk::raii::Semaphore>& getPresentCompleteSemaphore() const { return _presentCompleteSemaphore; }

		/**
		 * @brief Returns a const reference to the vector of semaphores that signals rendering completion.
		 * @return A const reference to the internal vector of vk::raii::Semaphore objects used to indicate that rendering has finished.
		 */
		inline const std::vector<vk::raii::Semaphore>& getRenderFinishedSemaphore() const { return _renderFinishedSemaphore; }

		/**
		 * @brief Returns a const reference to the vector of fences used for synchronization.
		 * @return A const reference to the internal vector of vk::raii::Fence objects.
		 */
		inline const std::vector<vk::raii::Fence>& getInFlightFences() const { return _inFlightFences; }

	private:

		/**
		 * @brief Creates synchronization objects (semaphores and fences).
		 */
		void createSyncObjects();

	private:

		// Reference Variables
		const vk::raii::Device* _logicalDevice;                    ///< Pointer to the logical device
		const std::vector<vk::Image>* _swapChainImages;            ///< Pointer to swapchain images

		std::vector<vk::raii::Semaphore> _presentCompleteSemaphore;  ///< Semaphores signaling image presentation completion
		std::vector<vk::raii::Semaphore> _renderFinishedSemaphore;   ///< Semaphores signaling rendering completion
		std::vector<vk::raii::Fence> _inFlightFences;                ///< Fences for CPU-GPU synchronization
	};
}