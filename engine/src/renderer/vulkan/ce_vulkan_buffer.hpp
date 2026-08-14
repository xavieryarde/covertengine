#pragma once

#include "ce/ce_logger.hpp"
#include "ce/ce_types.hpp"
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

	class VulkanContext;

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

		void init(VulkanContext& ctx);

		void createVertexBuffer(const std::vector<Vertex>& vertices);

		void createIndexBuffer(const std::vector<uint32_t>& indices);

		void createUniformBuffers();

		void updateUniformBuffer(uint32_t currentImage);

		void createDescriptorPool();

		void createDescriptorSets(const vk::raii::DescriptorSetLayout& descriptorSetLayout);

		[[nodiscard]] vk::raii::ImageView createImageView(VkImage image, vk::Format format, vk::ImageAspectFlags aspectFlags, uint32_t mipLevels);

		void createTexture(const std::string& texturePath, const createTextureOptions& options = { true });

		void createTextureFromMemory(const unsigned char* pixels, int width, int height, int channels, const createTextureOptions& options = { true });

		void createTextureKTX(const std::string& texturePath, const createTextureOptions& options = {});

		void createTextureKTXFromMemory(const unsigned char* data, size_t size, const createTextureOptions& options = {});

	private:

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

		VulkanContext* _ctx;

	};
}