#pragma once

#include "ce/ce_logger.hpp"
#include "ce_vulkan_utils.hpp"
#include <vulkan/vulkan_raii.hpp>
#include <SDL3/SDL.h>
#include <vector>
#include <assert.h>

namespace ce::renderer
{
	class VulkanContext;

	class VulkanSwapchain
	{
	public:

		/**
		 * @brief Default constructor that creates a VulkanSwapchain object.
		 */
		VulkanSwapchain();

		/**
		 * @brief Destroys the VulkanSwapchain object and cleans up resources.
		 */
		~VulkanSwapchain();

		// Delete copy and move constructors and assignment operators to prevent copying or moving
		VulkanSwapchain(const VulkanSwapchain&) = delete;
		VulkanSwapchain& operator=(const VulkanSwapchain&) = delete;
		VulkanSwapchain(VulkanSwapchain&&) = delete;
		VulkanSwapchain& operator=(VulkanSwapchain&&) = delete;

		/**
		 * @brief Initializes the Vulkan swapchain.
		 * @param ctx The Vulkan context.
		 * @param width The width of window in pixels.
		 * @param height The height of window in pixels.
		 */
		void init(VulkanContext& ctx, int width, int height);

		/**
		 * @brief Recreates the swapchain (typically after window resize).
		 * @param width The width of window in pixels.
		 * @param height The height of window in pixels.
		 */
		void recreateSwapChain(int width, int height);

	private:

		/**
		 * @brief Creates the Vulkan swapchain.
		 * @param width The width of window in pixels.
		 * @param height The height of window in pixels.
		 */
		void createSwapChain(int width, int height);

		/**
		 * @brief Cleans up the Vulkan swapchain and associated resources.
		 */
		void cleanupSwapChain();

		/**
		 * @brief Determine the minimum number of swapchain images to use based on the given surface capabilities.
		 * @param surfaceCapabilities A const reference to vk::SurfaceCapabilitiesKHR that describes the surface's supported swapchain properties (including the reported minimum and maximum image counts).
		 * @return The chosen minimum number of images to request for the swapchain, computed from the provided surface capabilities.
		 */
		static uint32_t chooseSwapMinImageCount(vk::SurfaceCapabilitiesKHR const& surfaceCapabilities);

		/**
		 * @brief Selects the most suitable Vulkan surface format from the provided list for use by the swapchain.
		 * @param availableFormats List of formats supported by the surface.
		 * @return Selected surface format.
		 */
		static vk::SurfaceFormatKHR chooseSwapSurfaceFormat(std::vector<vk::SurfaceFormatKHR> const& availableFormats);

		/**
		 * @brief Selects the most suitable Vulkan present mode from the provided list for use by the swapchain.
		 * @param availablePresentModes List of present modes supported by the surface.
		 * @return Selected present mode.
		 */
		static vk::PresentModeKHR chooseSwapPresentMode(const std::vector<vk::PresentModeKHR>& availablePresentModes);

		/**
		 * @brief Chooses the swap extent (resolution) for the swapchain based on the surface capabilities and window size.
		 * @param capabilities A const reference to vk::SurfaceCapabilitiesKHR that describes the surface's supported swapchain properties (including current extent and min/max extents).
		 * @param width The width of window in pixels.
		 * @param height The height of window in pixels.
		 * @return The chosen swap extent as a vk::Extent2D structure.
		 */
		[[nodiscard]] vk::Extent2D chooseSwapExtent(const vk::SurfaceCapabilitiesKHR& capabilities, int width, int height);

		/**
		 * @brief Creates image views for each image in the swapchain.
		 */
		void createImageViews();

	private:

		// Reference variables
		VulkanContext* _ctx;

	};
}