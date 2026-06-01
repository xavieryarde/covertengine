#pragma once

#include "ce/ce_logger.hpp"
#include "ce/ce_types.hpp"
#include "ce_vulkan_utils.hpp"
#include <map>
#include <vector>
#include <set>
#include <vulkan/vulkan_raii.hpp>

namespace ce::renderer
{
	class VulkanContext;

	class VulkanDevice
	{
	public:

		/**
		 * @brief Default constructor that creates a VulkanDevice object.
		 */
		VulkanDevice();

		/**
		 * @brief Destroys the VulkanDevice object and cleans up resources.
		 */
		~VulkanDevice();

		// Delete copy and move constructor and assignment operator to prevent copying and moving
		VulkanDevice(const VulkanDevice&) = delete;
		VulkanDevice& operator=(const VulkanDevice&) = delete;
		VulkanDevice(VulkanDevice&&) = delete;
		VulkanDevice& operator=(VulkanDevice&&) = delete;

		/**
		 * @brief Initializes the Vulkan device.
		 * @param ctx The Vulkan context.
		 */
		void init(VulkanContext& ctx);

	private:

		/**
		 * @brief Selects a suitable physical device (GPU) for Vulkan operations.
		 */
		void pickPhysicalDevice();

		/**
		 * @brief Creates and initializes a logical device.
		 */
		void createLogicalDevice();

		/**
		 * @brief Gets the max samples supported by the hardware.
		 * @return The maximum samples supported.
		 */
		vk::SampleCountFlagBits getMaxUsableSampleCount();

		/**
		 * @brief Resolves the requested MSAA level to a supported sample count.
		 * Falls back to the highest supported level if the requested level is unavailable.
		 * @param requested The requested MSAA sample count.
		 * @return The actual sample count to use.
		 */
		vk::SampleCountFlagBits resolveMsaaSamples(MsaaSamples requested);

		/**
		 * @brief Add supported extensions. 
		 */
		void addSupportedOptionalExtensions();

	private:

		VulkanContext* _ctx;

		const std::vector<const char*> _requiredDeviceExtension = { 
			vk::KHRSwapchainExtensionName
		};

		const std::vector<const char*> _optionalDeviceExtensions = {

			vk::KHRSpirv14ExtensionName,
			vk::KHRSynchronization2ExtensionName,
			vk::KHRCreateRenderpass2ExtensionName,
		
			vk::KHRDynamicRenderingExtensionName,
			vk::KHRGetPhysicalDeviceProperties2ExtensionName,
			vk::KHRDepthStencilResolveExtensionName,
			vk::EXTDescriptorIndexingExtensionName,
			vk::EXTRobustness2ExtensionName,
			vk::KHRDynamicRenderingLocalReadExtensionName,
			vk::EXTShaderTileImageExtensionName,
			vk::KHRDeferredHostOperationsExtensionName,
			vk::KHRAccelerationStructureExtensionName,
			vk::KHRRayQueryExtensionName
		};

		std::vector<const char*> _deviceExtensions;
	};
}