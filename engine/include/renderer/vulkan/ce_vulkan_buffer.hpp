#pragma once

#include "core/ce_logger.hpp"
#include "core/ce_shared.hpp"
#include <vulkan/vulkan_raii.hpp>
#include <vma/vk_mem_alloc.h>
#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <chrono>
#include <cstring>
#include <vector>
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <ktx.h>

namespace ce::renderer
{
	class VulkanBuffer
	{
	public:

		VulkanBuffer();

		~VulkanBuffer();

		// Delete copy and move constructors and assignment operators to prevent copying or moving
		VulkanBuffer(const VulkanBuffer&) = delete;
		VulkanBuffer& operator=(const VulkanBuffer&) = delete;
		VulkanBuffer(VulkanBuffer&&) = delete;
		VulkanBuffer& operator=(VulkanBuffer&&) = delete;

		void init(const vk::raii::PhysicalDevice& physicalDevice, const vk::raii::Device& logicalDevice, const vk::raii::Queue& queue, const vk::Extent2D& swapChainExtent, const vk::raii::CommandPool& commandPool, const vk::raii::Instance& instance);

		void createVertexBuffer(const std::vector<Vertex>& vertices);

		void createIndexBuffer(const std::vector<uint32_t>& indices);

		void createUniformBuffers();

		void updateUniformBuffer(uint32_t currentImage);

		void createDescriptorPool();

		void createDescriptorSets(const vk::raii::DescriptorSetLayout& descriptorSetLayout);

		void createImage(uint32_t width, uint32_t height, uint32_t mipLevels, vk::SampleCountFlagBits numSamples, vk::Format format, vk::ImageTiling tiling, vk::ImageUsageFlags usage, VkImage& image, VmaAllocation& allocation);

		[[nodiscard]] vk::raii::ImageView createImageView(VkImage image, vk::Format format, vk::ImageAspectFlags aspectFlags, uint32_t mipLevels);

		void createTexture(const std::string& texturePath, const createTextureOptions& options = {true});

		void createTextureFromMemory(const unsigned char* pixels, int width, int height, int channels, const createTextureOptions& options = {true});
		
		void createTextureKTX(const std::string& texturePath, const createTextureOptions& options = {});

		void createTextureKTXFromMemory(const unsigned char* data, size_t size, const createTextureOptions& options = {});

		inline VkBuffer getVertexBuffer() const { return _vertexBuffer; }

		inline VkBuffer getIndexBuffer() const { return _indexBuffer; }

		inline const std::vector<vk::raii::DescriptorSet>& getDescriptorSets() const { return _descriptorSets; }

		inline VmaAllocator getAllocator() const { return _allocator; }

		inline const vk::raii::Sampler& getTextureSampler() const { return _textureSampler; }

		inline const vk::raii::ImageView& getTextureImageView() const { return _textureImageView; }

		inline bool hasTexture() const { return _textureImage != VK_NULL_HANDLE; }

	private:

		void createBuffer(vk::DeviceSize size, vk::BufferUsageFlags usage, VmaMemoryUsage memoryUsage, VmaAllocationCreateFlags memoryFlags, VkBuffer& buffer, VmaAllocation& allocation);

		void copyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, vk::DeviceSize size);

		void transitionImageLayout(VkImage image, vk::ImageLayout oldLayout, vk::ImageLayout newLayout, uint32_t mipLevels);

		void copyBufferToImage(VkBuffer buffer, VkImage image, uint32_t width, uint32_t height);

		void copyBufferKTXToImage(VkBuffer stagingBuffer, ktxTexture* kTexture, uint32_t texWidth, uint32_t texHeight, uint32_t mipLevels, bool needsRGBtoRGBAConversion = false);

		std::unique_ptr<vk::raii::CommandBuffer> beginSingleTimeCommands();

		void endSingleTimeCommands(vk::raii::CommandBuffer& commandBuffer);

		void createTextureImage(const std::string& texturePath, bool genMipmap);

		void createTextureImageFromMemory(const unsigned char* pixels, int width, int height, int channels, bool genMipmap);

		void createTextureImageKTX(const std::string& texturePath, bool genMipmap);

		void createTextureImageKTXFromMemory(const unsigned char* data, size_t size, bool genMipmap);

		void generateMipmaps(VkImage image, vk::Format imageFormat, int32_t texWidth, int32_t texHeight, uint32_t mipLevels);

		void createTextureImageView();

		void createTextureSampler(Filter filter, Filter mipmapFilter, WrapMode wrap);

	private:

		// Reference Variables
		const vk::raii::PhysicalDevice* _physicalDevice;
		const vk::raii::Device* _logicalDevice;	
		const vk::raii::Queue* _queue;
		const vk::Extent2D* _swapChainExtent;
		const vk::raii::CommandPool* _commandPool;

		VmaAllocator _allocator;
		uint32_t _mipLevels;
		VkImage _textureImage;
		VmaAllocation _textureAllocation;
		vk::raii::ImageView _textureImageView;
		vk::raii::Sampler _textureSampler;
		vk::Format _textureImageFormat;
		std::string _currentTexturePath;
		VkBuffer _vertexBuffer;
		VmaAllocation _vertexAllocation;
		VkBuffer _indexBuffer;
		VmaAllocation _indexAllocation;
		std::vector<VkBuffer> _uniformBuffers;
		std::vector<VmaAllocation> _uniformAllocations;
		std::vector<void*> _uniformBuffersMapped;
		vk::raii::DescriptorPool _descriptorPool;
		std::vector<vk::raii::DescriptorSet> _descriptorSets;
	};
}