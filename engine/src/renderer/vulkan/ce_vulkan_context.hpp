#pragma once

#include <vulkan/vulkan_raii.hpp>
#include <vma/vk_mem_alloc.h>
#include <optional>

namespace ce::renderer
{

    struct QueueFamilyIndices
    {
        std::optional<uint32_t> _graphicsFamily = std::nullopt;
        std::optional<uint32_t> _presentFamily = std::nullopt;
        std::optional<uint32_t> _computeFamily = std::nullopt;
        std::optional<uint32_t> _transferFamily = std::nullopt; 

        [[nodiscard]] bool isComplete() const
        {
            return _graphicsFamily.has_value() && _presentFamily.has_value() && _computeFamily.has_value();
        }
    };

    struct VulkanContext
    {
        // Instance
        vk::raii::Instance _instance = nullptr;
        vk::raii::DebugUtilsMessengerEXT _debugMessenger = nullptr;

        // Surface
        vk::raii::SurfaceKHR _surface = nullptr;

        // Device
        vk::raii::PhysicalDevice _physicalDevice = nullptr;
        vk::raii::Device _device = nullptr;

        // Queues
        vk::raii::Queue _graphicsQueue = nullptr;
        vk::raii::Queue _presentQueue = nullptr;
        vk::raii::Queue _computeQueue = nullptr;
        vk::raii::Queue _transferQueue = nullptr;

        // Queue family indices
        QueueFamilyIndices _queueFamilyIndices;

        // Memory
        VmaAllocator _allocator = nullptr;

        // Swapchain
        vk::raii::SwapchainKHR _swapchain = nullptr;
        std::vector<vk::Image> _swapChainImages;
        vk::SurfaceFormatKHR _swapChainSurfaceFormat;
        vk::Extent2D _swapchainExtent = { 0, 0 };
        std::vector<vk::raii::ImageView> _swapChainImageViews;
        std::vector<vk::ImageLayout> swapChainImageLayouts;

        int MAX_FRAMES_IN_FLIGHT = 0;
    };
}