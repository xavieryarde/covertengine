#pragma once
#include "ce_vulkan_context.hpp"

namespace ce::renderer
{

    static inline QueueFamilyIndices findQueueFamilies(const vk::raii::PhysicalDevice& device, const vk::raii::SurfaceKHR& surface)
    {
        QueueFamilyIndices indices;

        // Get queue family properties
        std::vector<vk::QueueFamilyProperties> queueFamilies = device.getQueueFamilyProperties();

        // Find queue families that support graphics, compute, present, and (optionally) a dedicated transfer queue
        for (uint32_t i = 0; i < queueFamilies.size(); i++)
        {
            const auto& qf = queueFamilies[i];
            // Check for graphics support
            if ((qf.queueFlags & vk::QueueFlagBits::eGraphics) && !indices._graphicsFamily.has_value())
            {
                indices._graphicsFamily = i;
            }
            // Check for compute support
            if ((qf.queueFlags & vk::QueueFlagBits::eCompute) && !indices._computeFamily.has_value())
            {
                indices._computeFamily = i;
            }
            // Check for present support
            if (!indices._presentFamily.has_value() && device.getSurfaceSupportKHR(i, surface))
            {
                indices._presentFamily = i;
            }
            // Prefer a dedicated transfer queue (transfer bit set, but NOT graphics) if available
            if ((qf.queueFlags & vk::QueueFlagBits::eTransfer) && !(qf.queueFlags & vk::QueueFlagBits::eGraphics))
            {
                if (!indices._transferFamily.has_value())
                {
                    indices._transferFamily = i;
                }
            }
            // If all required queue families are found, we can still continue to try find a dedicated transfer queue
            if (indices.isComplete() && indices._transferFamily.has_value())
            {
                // Found everything including dedicated transfer
                break;
            }
        }

        // Fallback: if no dedicated transfer queue, reuse graphics queue for transfer
        if (!indices._transferFamily.has_value() && indices._graphicsFamily.has_value())
        {
            indices._transferFamily = indices._graphicsFamily;
        }

        return indices;
    }

    static inline SwapChainSupportDetails querySwapChainSupport(const vk::raii::PhysicalDevice& device, const vk::raii::SurfaceKHR& surface)
    {
        SwapChainSupportDetails details;

        // Get surface capabilities
        details.capabilities = device.getSurfaceCapabilitiesKHR(*surface);

        // Get surface formats
        details.formats = device.getSurfaceFormatsKHR(*surface);

        // Get present modes
        details.presentModes = device.getSurfacePresentModesKHR(*surface);

        return details;
    }

}