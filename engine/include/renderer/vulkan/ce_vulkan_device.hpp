#pragma once

#include "core/ce_logger.hpp"
#include "core/ce_shared.hpp"
#include <map>
#include <vector>
#include <vulkan/vulkan_raii.hpp>

namespace ce::renderer
{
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
		 * @brief Returns a const reference to the RAII Vulkan physical device associated with this object.
		 * @return A const reference to the vk::raii::PhysicalDevice representing the physical device.
		 */
		inline const vk::raii::PhysicalDevice& getPhysicalDevice() const { return _physicalDevice; }

		/**
		 * @brief Returns a const reference to the Vulkan logical device associated with this object.
		 * @return A const reference to the associated vk::raii::Device.
		 */
		inline const vk::raii::Device& getLogicalDevice() const { return _logicalDevice; }

		/**
		 * @brief Returns a const reference to the object's queue index.
		 * @return A const reference to the object's internal _queueIndex (uint32_t).
		 */
		inline const uint32_t& getQueueIndex() const { return _queueIndex; }

		/**
		 * @brief Returns a const reference to the Vulkan queue associated with this object.
		 * @return A const reference to the vk::raii::Queue representing the queue.
		 */
		inline const vk::raii::Queue& getQueue() const { return _queue; }

		/**
		 * @brief Returns a const reference to the active MSAA sample count.
		 * @return A const reference to the _msaaSamples.
		 */
		inline const vk::SampleCountFlagBits& getMsaaSamples() const { return _msaaSamples; }

		/**
		 * @brief Gets the maximum MSAA sample count supported by the hardware.
		 * @return The maximum supported sample count.
		 */
		inline vk::SampleCountFlagBits getMaxSupportedMsaa() const { return _maxSupportedMsaa; }

		/**
		 * @brief Initializes the Vulkan device with the specified MSAA configuration.
		 * @param instance The Vulkan instance to use for device creation.
		 * @param surface The Vulkan surface associated with the device.
		 * @param requestedMsaa The desired MSAA sample count. Will fallback to the highest supported if unavailable.
		 */
		void init(const vk::raii::Instance& instance, const vk::raii::SurfaceKHR& surface, MsaaSamples requestedMsaa = MsaaSamples::Max);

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

	private:
		// Reference variables
		const vk::raii::Instance* _instance;                       ///< Pointer to the Vulkan instance
		const vk::raii::SurfaceKHR* _surface;                      ///< Pointer to the window surface

		vk::raii::PhysicalDevice _physicalDevice;                  ///< Selected physical device (GPU)
		vk::raii::Device _logicalDevice;                           ///< Logical device for Vulkan operations
		vk::SampleCountFlagBits _msaaSamples;                      ///< Active MSAA sample count
		vk::SampleCountFlagBits _maxSupportedMsaa;                 ///< Maximum MSAA supported by hardware
		uint32_t _queueIndex = ~0;                                 ///< Queue family index (initialized to invalid value)
		vk::raii::Queue _queue;                                    ///< Graphics queue
		std::vector<const char*> requiredDeviceExtension = {       ///< Required device extensions
			vk::KHRSwapchainExtensionName,
			vk::KHRSpirv14ExtensionName,
			vk::KHRSynchronization2ExtensionName,
			vk::KHRCreateRenderpass2ExtensionName
		};
	};
}