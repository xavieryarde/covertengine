#pragma once

#include <vulkan/vulkan_raii.hpp>
#include <vma/vk_mem_alloc.h>
#include <optional>
#include <functional>
#include "ce/ce_types.hpp"
#include "platform/ce_window.hpp"
#include <SDL3/SDL.h>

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

    struct SwapChainSupportDetails
    {
        vk::SurfaceCapabilitiesKHR capabilities;
        std::vector<vk::SurfaceFormatKHR> formats;
        std::vector<vk::PresentModeKHR> presentModes;
    };

    struct VulkanContext
    {
        bool _descriptorIndexingEnabled = false;
        bool _storageAfterBindEnabled = false;
        bool _robustness2Enabled = false;
        bool _dynamicRenderingLocalReadEnabled = false;
        bool _shaderTileImageEnabled = false;
        bool _rayQueryEnabled = false;
        bool _accelerationStructureEnabled = false;
        bool _rayQueryStaticOnly = false;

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
        vk::raii::SwapchainKHR _swapChain = nullptr;
        std::vector<vk::Image> _swapChainImages;
        vk::SurfaceFormatKHR _swapChainSurfaceFormat;
        vk::Extent2D _swapChainExtent = { 0, 0 };
        std::vector<vk::raii::ImageView> _swapChainImageViews;
        std::vector<vk::ImageLayout> _swapChainImageLayouts;
        vk::Format _swapChainImageFormat = vk::Format::eUndefined;
        std::function<void()> _recreateSwapchain;

        // MSAA
        MsaaSamples _requestedMsaa;
        vk::SampleCountFlagBits _msaaSamples;
        vk::SampleCountFlagBits _maxSupportedMsaa;

        // Window
        ce::platform::Window* _window;

        int MAX_FRAMES_IN_FLIGHT = 0;

    };
}