#pragma once

#include "core/ce_logger.hpp"
#include <vulkan/vulkan_raii.hpp>
#include <SDL3/SDL.h>
#include <vector>
#include <assert.h>

namespace ce::renderer
{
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
		 * @param window The SDL_Window pointer associated with the swapchain.
		 * @param physicalDevice The Vulkan physical device to use for swapchain creation.
		 * @param logicalDevice The Vulkan logical device to use for swapchain creation.
		 * @param surface The Vulkan surface associated with the swapchain.
		 */
		void init(SDL_Window* window, const vk::raii::PhysicalDevice& physicalDevice, const vk::raii::Device& logicalDevice, const vk::raii::SurfaceKHR& surface);

		/**
		 * @brief Returns the swap chain as a const reference.
		 * @return A const reference to the vk::raii::SwapchainKHR that represents the swap chain.
		 */
		inline const vk::raii::SwapchainKHR& getSwapChain() const { return _swapChain; }

		/**
		 * @brief Returns the swap chain's surface format as a const reference.
		 * @return A const reference to the vk::SurfaceFormatKHR that represents the swap chain surface format.
		 */
		inline const vk::SurfaceFormatKHR& getSwapChainSurfaceFormat() const { return _swapChainSurfaceFormat; }

		/**
		 * @brief Returns a constant reference to the container holding the swap chain's vk::Image objects.
		 * @return A const reference to the std::vector<vk::Image> that stores the swap chain images (_swapChainImages).
		 */
		inline const std::vector<vk::Image>& getSwapChainImages() const { return _swapChainImages; }

		/**
		 * @brief Returns the swap chain's image views as a const reference.
		 * @return A const reference to the vector of image views.
		 */
		inline const std::vector<vk::raii::ImageView>& getSwapChainImageViews() const { return _swapChainImageViews; }

		/**
		 * @brief Returns the swap chain's extent (resolution) as a const reference.
		 * @return A const reference to the vk::Extent2D that represents the swap chain extent.
		 */
		inline const vk::Extent2D& getSwapChainExtent() const { return _swapChainExtent; }

		/**
		 * @brief Recreates the swapchain (typically after window resize).
		 */
		void recreateSwapChain();

	private:

		/**
		 * @brief Creates the Vulkan swapchain.
		 */
		void createSwapChain();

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
		 * @return The chosen swap extent as a vk::Extent2D structure.
		 */
		[[nodiscard]] vk::Extent2D chooseSwapExtent(const vk::SurfaceCapabilitiesKHR& capabilities);

		/**
		 * @brief Creates image views for each image in the swapchain.
		 */
		void createImageViews();

	private:

		// Reference variables
		SDL_Window* _window;                                       ///< Pointer to the SDL window
		const vk::raii::SurfaceKHR* _surface;                      ///< Pointer to the window surface
		const vk::raii::PhysicalDevice* _physicalDevice;           ///< Pointer to the physical device
		const vk::raii::Device* _logicalDevice;                    ///< Pointer to the logical device

		vk::raii::SwapchainKHR _swapChain;                         ///< Swapchain object
		std::vector<vk::Image> _swapChainImages;                   ///< Swapchain images
		vk::SurfaceFormatKHR _swapChainSurfaceFormat;              ///< Surface format (color space and format)
		vk::Extent2D _swapChainExtent;                             ///< Swapchain resolution
		std::vector<vk::raii::ImageView> _swapChainImageViews;     ///< Image views for swapchain images

	};
}