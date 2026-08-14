#pragma once

#include <vulkan/vulkan_raii.hpp>
#include <optional>
#include <functional>
#include "ce/ce_types.hpp"
#include "platform/ce_window.hpp"
#include "renderer/vulkan/ce_vulkan_memory.hpp"
#include <SDL3/SDL.h>

namespace ce::renderer
{
	constexpr int MAX_FRAMES_IN_FLIGHT = 2;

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
		bool _sampleShadingEnabled = false;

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
		VulkanAllocator _memAllocator;

		// Swapchain
		vk::raii::SwapchainKHR _swapChain = nullptr;
		std::vector<vk::Image> _swapChainImages;
		vk::SurfaceFormatKHR _swapChainSurfaceFormat;
		vk::Extent2D _swapChainExtent = { 0, 0 };
		std::vector<vk::raii::ImageView> _swapChainImageViews;
		std::vector<vk::ImageLayout> _swapChainImageLayouts;
		vk::Format _swapChainImageFormat = vk::Format::eUndefined;

		// Buffer
		uint32_t _mipLevels;
		VulkanAllocator::ImageAllocation _textureImage;
		vk::raii::ImageView _textureImageView = nullptr;
		vk::raii::Sampler _textureSampler = nullptr;
		vk::Format _textureImageFormat ;
		std::string _currentTexturePath;
		VulkanAllocator::BufferAllocation _vertexBuffer;
		VulkanAllocator::BufferAllocation _indexBuffer;
		std::vector<VulkanAllocator::BufferAllocation> _uniformBuffers;
		vk::raii::DescriptorPool _descriptorPool = nullptr;
		std::vector<vk::raii::DescriptorSet> _descriptorSets;

		// Pipeline
		vk::raii::DescriptorSetLayout _descriptorSetLayout = nullptr;
		vk::raii::PipelineLayout _pipelineLayout = nullptr;
		vk::raii::Pipeline _graphicsPipeline = nullptr;

		// Command Pool
		VulkanAllocator::ImageAllocation _colorImage;
		vk::raii::ImageView _colorImageView = nullptr;
		VulkanAllocator::ImageAllocation _depthImage;
		vk::raii::ImageView _depthImageView = nullptr;
		vk::raii::CommandPool _commandPool = nullptr;
		std::vector<vk::raii::CommandBuffer> _commandBuffers;
		uint32_t _currentFrame = 0;
		vk::ClearColorValue _clearColor;
		uint32_t _vertexCount = 0;
		uint32_t _indexCount = 0;

		// Synchronization
		std::vector<vk::raii::Semaphore> _presentCompleteSemaphore;
		std::vector<vk::raii::Semaphore> _renderFinishedSemaphore;
		std::vector<vk::raii::Fence> _inFlightFences;

		// MSAA
		MsaaSamples _requestedMsaa;
		vk::SampleCountFlagBits _msaaSamples;
		vk::SampleCountFlagBits _maxSupportedMsaa;
	};
}