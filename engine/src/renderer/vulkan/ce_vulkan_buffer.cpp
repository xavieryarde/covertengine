#include "renderer/vulkan/ce_vulkan_buffer.hpp"
#include <filesystem>

namespace ce::renderer
{
	VulkanBuffer::VulkanBuffer()
		: _physicalDevice{ nullptr }
		, _logicalDevice{ nullptr }
		, _queue{ nullptr }
		, _swapChainExtent{ nullptr }
		, _commandPool{ nullptr }
		, _allocator{ nullptr }
		, _mipLevels{ 0 }
		, _textureImage{ VK_NULL_HANDLE }
		, _textureAllocation{ nullptr }
		, _textureImageView{ nullptr }
		, _textureSampler{ nullptr }
		, _textureImageFormat{ vk::Format::eUndefined }
		, _currentTexturePath{ "" }
		, _vertexBuffer{ VK_NULL_HANDLE }
		, _vertexAllocation{ nullptr }
		, _indexBuffer{ VK_NULL_HANDLE }
		, _indexAllocation{ nullptr }
		, _uniformBuffers{}
		, _uniformAllocations{}
		, _uniformBuffersMapped{}
		, _descriptorPool{ nullptr }
		, _descriptorSets{}
	{
		CE_LOG_DEBUG("Vulkan buffer constructor called");
	}

	VulkanBuffer::~VulkanBuffer()
	{
		_textureSampler = nullptr;
		_textureImageView = nullptr;

		if (_vertexBuffer != VK_NULL_HANDLE)
			vmaDestroyBuffer(_allocator, _vertexBuffer, _vertexAllocation);

		if (_indexBuffer != VK_NULL_HANDLE)
			vmaDestroyBuffer(_allocator, _indexBuffer, _indexAllocation);

		if (_textureImage != VK_NULL_HANDLE)
			vmaDestroyImage(_allocator, _textureImage, _textureAllocation);

		for (size_t i = 0; i < _uniformBuffers.size(); i++)
		{
			if (_uniformBuffersMapped[i])
				vmaUnmapMemory(_allocator, _uniformAllocations[i]);

			vmaDestroyBuffer(_allocator, _uniformBuffers[i], _uniformAllocations[i]);
		}

		if (_allocator)
			vmaDestroyAllocator(_allocator);

		CE_LOG_DEBUG("Vulkan buffer destructor called");
	}

	void VulkanBuffer::init(const vk::raii::PhysicalDevice& physicalDevice, const vk::raii::Device& logicalDevice, const vk::raii::Queue& queue, const vk::Extent2D& swapChainExtent, const vk::raii::CommandPool& commandPool, const vk::raii::Instance& instance)
	{
		_physicalDevice = &physicalDevice;
		_logicalDevice = &logicalDevice;
		_queue = &queue;
		_swapChainExtent = &swapChainExtent;
		_commandPool = &commandPool;

		// Create VMA allocator
		VmaAllocatorCreateInfo allocatorInfo{};
		allocatorInfo.vulkanApiVersion = VULKAN_API_VERSION;
		allocatorInfo.physicalDevice = *physicalDevice;
		allocatorInfo.device = *logicalDevice;
		allocatorInfo.instance = *instance;

		if (vmaCreateAllocator(&allocatorInfo, &_allocator) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to create VMA allocator!");
		}

		CE_LOG_INFO("VMA allocator created successfully");
	}

	void VulkanBuffer::createTexture(const std::string& texturePath, const createTextureOptions& options)
	{
		std::filesystem::path normalizedPath = std::filesystem::path(texturePath).make_preferred().lexically_normal();
		std::string normalizedPathStr = normalizedPath.string();
		
		// If the same texture is already loaded, reuse it
		if (_textureImage != VK_NULL_HANDLE && _currentTexturePath == normalizedPathStr)
		{
			CE_LOG_DEBUG("Texture already loaded, reusing: " << texturePath);
			return;
		}

		// Destroy previous texture if it exists
		if (_textureImage != VK_NULL_HANDLE)
		{
			vmaDestroyImage(_allocator, _textureImage, _textureAllocation);
			_textureImage = VK_NULL_HANDLE;
			_textureAllocation = nullptr;
		}

		createTextureImage(texturePath, options.genMipmap);
		createTextureImageView();
		createTextureSampler(options.filter, options.mipmapFilter, options.wrap);
		
		// Store the path for future reuse checks
		_currentTexturePath = normalizedPathStr;

		CE_LOG_INFO("Texture created: " << texturePath);
	}

	void VulkanBuffer::createTextureFromMemory(const unsigned char* pixels, int width, int height, int channels, const createTextureOptions& options)
	{
		if (_textureImage != VK_NULL_HANDLE)
		{
			vmaDestroyImage(_allocator, _textureImage, _textureAllocation);
			_textureImage = VK_NULL_HANDLE;
			_textureAllocation = nullptr;
		}

		createTextureImageFromMemory(pixels, width, height, channels, options.genMipmap);
		createTextureImageView();
		createTextureSampler(options.filter, options.mipmapFilter, options.wrap);

		CE_LOG_INFO("Texture created from decoded data");
	}

	void VulkanBuffer::createTextureKTXFromMemory(const unsigned char* data, size_t size, const createTextureOptions& options)
	{
		if (_textureImage != VK_NULL_HANDLE)
		{
			vmaDestroyImage(_allocator, _textureImage, _textureAllocation);
			_textureImage = VK_NULL_HANDLE;
			_textureAllocation = nullptr;
		}

		createTextureImageKTXFromMemory(data, size, options.genMipmap);
		createTextureImageView();
		createTextureSampler(options.filter, options.mipmapFilter, options.wrap);

		CE_LOG_INFO("Texture created from decoded data");
	}

	void VulkanBuffer::createTextureKTX(const std::string& texturePath, const createTextureOptions& options)
	{
		std::filesystem::path normalizedPath = std::filesystem::path(texturePath).make_preferred().lexically_normal();
		std::string normalizedPathStr = normalizedPath.string();
		
		// If the same texture is already loaded, reuse it
		if (_textureImage != VK_NULL_HANDLE && _currentTexturePath == normalizedPathStr)
		{
			CE_LOG_DEBUG("Texture already loaded, reusing: " << texturePath);
			return;
		}

		// Destroy previous texture if it exists
		if (_textureImage != VK_NULL_HANDLE)
		{
			vmaDestroyImage(_allocator, _textureImage, _textureAllocation);
			_textureImage = VK_NULL_HANDLE;
			_textureAllocation = nullptr;
		}

		createTextureImageKTX(texturePath, options.genMipmap);
		createTextureImageView();
		createTextureSampler(options.filter, options.mipmapFilter, options.wrap);
		
		// Store the path for future reuse checks
		_currentTexturePath = normalizedPathStr;

		CE_LOG_INFO("Texture created: " << texturePath);
	}

	void VulkanBuffer::createTextureImage(const std::string& texturePath, bool genMipmap)
	{
		SDL_Surface* surface = IMG_Load(texturePath.c_str());
		if (!surface)
		{
			throw std::runtime_error("failed to load texture image!");
		}

		// Convert to RGBA8 format if needed
		SDL_Surface* rgbaSurface = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
		SDL_DestroySurface(surface);

		if (!rgbaSurface)
		{
			throw std::runtime_error("failed to convert texture format!");
		}

		int texWidth = rgbaSurface->w;
		int texHeight = rgbaSurface->h;
		vk::DeviceSize imageSize = texWidth * texHeight * 4;

		_mipLevels = genMipmap ? static_cast<uint32_t>(std::floor(std::log2(std::max(texWidth, texHeight)))) + 1 : 1;

		VkBuffer stagingBuffer{};
		VmaAllocation stagingAllocation{};
		createBuffer(imageSize, vk::BufferUsageFlagBits::eTransferSrc, VMA_MEMORY_USAGE_AUTO, VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT, stagingBuffer, stagingAllocation);

		void* data{};
		vmaMapMemory(_allocator, stagingAllocation, &data);
		memcpy(data, rgbaSurface->pixels, imageSize);
		vmaUnmapMemory(_allocator, stagingAllocation);
		SDL_DestroySurface(rgbaSurface);

		vk::Format textureFormat = vk::Format::eR8G8B8A8Srgb;
		_textureImageFormat = textureFormat;

		createImage(texWidth, texHeight, _mipLevels, vk::SampleCountFlagBits::e1, textureFormat, vk::ImageTiling::eOptimal, vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled, _textureImage, _textureAllocation);
		transitionImageLayout(_textureImage, vk::ImageLayout::eUndefined, vk::ImageLayout::eTransferDstOptimal, _mipLevels);
		copyBufferToImage(stagingBuffer, _textureImage, static_cast<uint32_t>(texWidth), static_cast<uint32_t>(texHeight));

		if (genMipmap)
		{
			generateMipmaps(_textureImage, textureFormat, texWidth, texHeight, _mipLevels);
		}
		else
		{
			transitionImageLayout(_textureImage, vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eShaderReadOnlyOptimal, _mipLevels);
		}
		vmaDestroyBuffer(_allocator, stagingBuffer, stagingAllocation);
	}

	void VulkanBuffer::createTextureImageFromMemory(const unsigned char* pixels, int width, int height, int channels, bool genMipmap)
	{
		SDL_Surface* surface = SDL_CreateSurfaceFrom(width, height, SDL_PIXELFORMAT_RGBA32, (void*)pixels, width * 4);
		if (!surface)
		{
			throw std::runtime_error("failed to load texture image!");
		}

		int texWidth = surface->w;
		int texHeight = surface->h;
		vk::DeviceSize imageSize = texWidth * texHeight * 4;

		_mipLevels = genMipmap ? static_cast<uint32_t>(std::floor(std::log2(std::max(texWidth, texHeight)))) + 1 : 1;

		VkBuffer stagingBuffer{};
		VmaAllocation stagingAllocation{};
		createBuffer(imageSize, vk::BufferUsageFlagBits::eTransferSrc, VMA_MEMORY_USAGE_AUTO, VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT, stagingBuffer, stagingAllocation);

		void* data{};
		vmaMapMemory(_allocator, stagingAllocation, &data);
		memcpy(data, surface->pixels, imageSize);
		vmaUnmapMemory(_allocator, stagingAllocation);
		SDL_DestroySurface(surface);

		vk::Format textureFormat = vk::Format::eR8G8B8A8Srgb;
		_textureImageFormat = textureFormat;

		createImage(texWidth, texHeight, _mipLevels, vk::SampleCountFlagBits::e1, textureFormat, vk::ImageTiling::eOptimal, vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled, _textureImage, _textureAllocation);
		transitionImageLayout(_textureImage, vk::ImageLayout::eUndefined, vk::ImageLayout::eTransferDstOptimal, _mipLevels);
		copyBufferToImage(stagingBuffer, _textureImage, static_cast<uint32_t>(texWidth), static_cast<uint32_t>(texHeight));
		if (genMipmap)
		{
			generateMipmaps(_textureImage, textureFormat, texWidth, texHeight, _mipLevels);
		}
		else
		{
			transitionImageLayout(_textureImage, vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eShaderReadOnlyOptimal, _mipLevels);
		}

		vmaDestroyBuffer(_allocator, stagingBuffer, stagingAllocation);
	}

	void VulkanBuffer::createTextureImageKTX(const std::string& texturePath, bool genMipmap)
	{
		ktxTexture* kTexture;
		KTX_error_code result = ktxTexture_CreateFromNamedFile(
			texturePath.c_str(),
			KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT,
			&kTexture);

		if (result != KTX_SUCCESS)
		{
			throw std::runtime_error("failed to load ktx texture image!");
		}

		vk::Format textureFormat;
		bool needsRGBtoRGBAConversion = false;

		if (kTexture->classId == ktxTexture2_c)
		{
			auto* ktx2 = reinterpret_cast<ktxTexture2*>(kTexture);
			textureFormat = static_cast<vk::Format>(ktx2->vkFormat);

			// Check if we need to convert RGB to RGBA
			switch (textureFormat)
			{
				case vk::Format::eR8G8B8Srgb:
					textureFormat = vk::Format::eR8G8B8A8Srgb;
					needsRGBtoRGBAConversion = true;
					CE_LOG_DEBUG("Converting RGB (R8G8B8Srgb) to RGBA (R8G8B8A8Srgb) for compatibility");
					break;

				case vk::Format::eR8G8B8Unorm:
					textureFormat = vk::Format::eR8G8B8A8Unorm;
					needsRGBtoRGBAConversion = true;
					CE_LOG_DEBUG("Converting RGB (R8G8B8Unorm) to RGBA (R8G8B8A8Unorm) for compatibility");
					break;

				case vk::Format::eB8G8R8Srgb:
					textureFormat = vk::Format::eB8G8R8A8Srgb;
					needsRGBtoRGBAConversion = true;
					CE_LOG_DEBUG("Converting RGB (B8G8R8Srgb) to RGBA (B8G8R8A8Srgb) for compatibility");
					break;

				case vk::Format::eB8G8R8Unorm:
					textureFormat = vk::Format::eB8G8R8A8Unorm;
					needsRGBtoRGBAConversion = true;
					CE_LOG_DEBUG("Converting RGB (B8G8R8Unorm) to RGBA (B8G8R8A8Unorm) for compatibility");
					break;

				case vk::Format::eUndefined:
					textureFormat = vk::Format::eR8G8B8A8Unorm;
					CE_LOG_DEBUG("Unknown KTX2 format, defaulting to RGBA (R8G8B8A8Unorm)");
					break;
			}
		}
		else
		{
			auto* ktx1 = reinterpret_cast<ktxTexture1*>(kTexture);

			switch (ktx1->glInternalformat)
			{
				case 0x1907: // GL_RGB
					textureFormat = vk::Format::eR8G8B8A8Unorm;
					needsRGBtoRGBAConversion = true;
					CE_LOG_DEBUG("Converting KTX1 RGB to RGBA for compatibility");
					break;

				case 0x8C40: // GL_SRGB
				case 0x8C41: // GL_SRGB8
					textureFormat = vk::Format::eR8G8B8A8Srgb;
					needsRGBtoRGBAConversion = true;
					CE_LOG_DEBUG("Converting KTX1 sRGB to RGBA for compatibility");
					break;

				case 0x80E0: // GL_BGR
					textureFormat = vk::Format::eB8G8R8A8Unorm;
					needsRGBtoRGBAConversion = true;
					CE_LOG_DEBUG("Converting KTX1 BGR to BGRA for compatibility");
					break;

				case 0x1908: // GL_RGBA
					textureFormat = vk::Format::eR8G8B8A8Unorm;
					CE_LOG_DEBUG("Converting KTX1 RGBA to RGBA (R8G8B8A8Unorm) for compatibility");
					break;

				case 0x8C42: // GL_SRGB_ALPHA
				case 0x8C43: // GL_SRGB8_ALPHA8
					textureFormat = vk::Format::eR8G8B8A8Srgb;
					CE_LOG_DEBUG("Converting KTX1 RGBA_Alpha to RGBA (R8G8B8A8Srgb) for compatibility");
					break;

				case 0x80E1: // GL_BGRA
					textureFormat = vk::Format::eB8G8R8A8Unorm;
					CE_LOG_DEBUG("Converting KTX1 BGRA to BGRA (B8G8R8A8Unorm) for compatibility");
					break;

				default:
					// Fallback to RGBA
					textureFormat = vk::Format::eR8G8B8A8Unorm;
					CE_LOG_DEBUG("Unknown KTX1 format, defaulting to RGBA (R8G8B8A8Unorm)");
					break;
			}
		}

		_textureImageFormat = textureFormat;

		uint32_t texWidth = kTexture->baseWidth;
		uint32_t texHeight = kTexture->baseHeight;

		if (kTexture->numLevels == 1 && genMipmap)
		{
			_mipLevels = static_cast<uint32_t>(std::floor(std::log2(std::max(texWidth, texHeight)))) + 1;
		}
		else
		{
			_mipLevels = kTexture->numLevels;
		}

		bool hasPreGeneratedMips = (kTexture->numLevels > 1);

		ktx_size_t ktxImageSize = ktxTexture_GetImageSize(kTexture, 0);
		ktx_uint8_t* ktxTextureData = ktxTexture_GetData(kTexture);
		
		VkBuffer stagingBuffer{};
		VmaAllocation stagingAllocation{};

		if (needsRGBtoRGBAConversion)
		{
			if (hasPreGeneratedMips)
			{
				
				ktx_size_t totalRGBASize = 0;
				for (uint32_t mipLevel = 0; mipLevel < _mipLevels; mipLevel++)
				{
					uint32_t mipWidth = std::max(1u, texWidth >> mipLevel);
					uint32_t mipHeight = std::max(1u, texHeight >> mipLevel);
					totalRGBASize += static_cast<ktx_size_t>(mipWidth) * static_cast<ktx_size_t>(mipHeight) * 4;
				}

				CE_LOG_DEBUG("Converting all mipmap levels - Buffer Size: " << totalRGBASize << " - Mip Levels: " << _mipLevels);

				createBuffer(totalRGBASize, vk::BufferUsageFlagBits::eTransferSrc, VMA_MEMORY_USAGE_AUTO, VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT, stagingBuffer, stagingAllocation);

				void* data{};
				vmaMapMemory(_allocator, stagingAllocation, &data);
				unsigned char* rgbaData = static_cast<unsigned char*>(data);

				// Convert each mipmap level from RGB to RGBA
				ktx_size_t rgbaOffset = 0;
				for (uint32_t mipLevel = 0; mipLevel < _mipLevels; mipLevel++)
				{
					uint32_t mipWidth = std::max(1u, texWidth >> mipLevel);
					uint32_t mipHeight = std::max(1u, texHeight >> mipLevel);

					ktx_size_t rgbOffset;
					ktxTexture_GetImageOffset(kTexture, mipLevel, 0, 0, &rgbOffset);
					unsigned char* rgbMipData = ktxTextureData + rgbOffset;

					for (size_t i = 0; i < mipWidth * mipHeight; i++)
					{
						rgbaData[rgbaOffset + i * 4 + 0] = rgbMipData[i * 3 + 0]; // R
						rgbaData[rgbaOffset + i * 4 + 1] = rgbMipData[i * 3 + 1]; // G
						rgbaData[rgbaOffset + i * 4 + 2] = rgbMipData[i * 3 + 2]; // B
						rgbaData[rgbaOffset + i * 4 + 3] = 255;                   // A
					}

					rgbaOffset += static_cast<ktx_size_t>(mipWidth) * static_cast<ktx_size_t>(mipHeight) * 4;
				}

				vmaUnmapMemory(_allocator, stagingAllocation);
			}
			else
			{
				
				ktx_size_t rgbaSize = static_cast<ktx_size_t>(texWidth) * static_cast<ktx_size_t>(texHeight) * 4;

				CE_LOG_DEBUG("Converting base level only - Buffer Size: " << rgbaSize << " - Mip Levels: " << _mipLevels);

				createBuffer(rgbaSize, vk::BufferUsageFlagBits::eTransferSrc, VMA_MEMORY_USAGE_AUTO, VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT, stagingBuffer, stagingAllocation);

				void* data{};
				vmaMapMemory(_allocator, stagingAllocation, &data);

				// Convert RGB to RGBA by adding alpha channel
				unsigned char* rgbaData = static_cast<unsigned char*>(data);
				for (size_t i = 0; i < texWidth * texHeight; i++)
				{
					rgbaData[i * 4 + 0] = ktxTextureData[i * 3 + 0]; // R
					rgbaData[i * 4 + 1] = ktxTextureData[i * 3 + 1]; // G
					rgbaData[i * 4 + 2] = ktxTextureData[i * 3 + 2]; // B
					rgbaData[i * 4 + 3] = 255;                       // A (fully opaque)
				}

				vmaUnmapMemory(_allocator, stagingAllocation);
			}
		}
		else
		{
			// Use data as-is
			ktx_size_t bufferSize = 0;

			if (hasPreGeneratedMips)
			{
				for (uint32_t i = 0; i < _mipLevels; i++)
				{
					bufferSize += ktxTexture_GetImageSize(kTexture, i);
				}
			}
			else
			{
				bufferSize = ktxImageSize;
			}

			CE_LOG_DEBUG("Buffer Size: " << bufferSize << " - " << "Ktx Image Size: " << ktxImageSize << " - " << "Mip Levels: " << _mipLevels);

			createBuffer(bufferSize, vk::BufferUsageFlagBits::eTransferSrc, VMA_MEMORY_USAGE_AUTO, VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT, stagingBuffer, stagingAllocation);

			void* data{};
			vmaMapMemory(_allocator, stagingAllocation, &data);
			memcpy(data, ktxTextureData, bufferSize);
			vmaUnmapMemory(_allocator, stagingAllocation);
		}

		createImage(texWidth, texHeight, _mipLevels, vk::SampleCountFlagBits::e1, textureFormat, vk::ImageTiling::eOptimal, vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled, _textureImage, _textureAllocation);

		if (hasPreGeneratedMips)
		{
			transitionImageLayout(_textureImage, vk::ImageLayout::eUndefined, vk::ImageLayout::eTransferDstOptimal, _mipLevels);
			copyBufferKTXToImage(stagingBuffer, kTexture, texWidth, texHeight, _mipLevels, needsRGBtoRGBAConversion);
			transitionImageLayout(_textureImage, vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eShaderReadOnlyOptimal, _mipLevels);
		}
		else
		{
			transitionImageLayout(_textureImage, vk::ImageLayout::eUndefined, vk::ImageLayout::eTransferDstOptimal, _mipLevels);
			copyBufferToImage(stagingBuffer, _textureImage, texWidth, texHeight);

			if (genMipmap)
			{
				generateMipmaps(_textureImage, textureFormat, texWidth, texHeight, _mipLevels);
			}
			else
			{
				transitionImageLayout(_textureImage, vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eShaderReadOnlyOptimal, _mipLevels);
			}
		}

		ktxTexture_Destroy(kTexture);
		vmaDestroyBuffer(_allocator, stagingBuffer, stagingAllocation);
	}

	void VulkanBuffer::createTextureImageKTXFromMemory(const unsigned char* data, size_t size, bool genMipmap)
	{
		ktxTexture* kTexture;
		KTX_error_code result = ktxTexture_CreateFromMemory(
			data, size,
			KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT,
			&kTexture
		);

		if (result != KTX_SUCCESS)
		{
			throw std::runtime_error("Failed to load KTX2 texture from memory: " + std::to_string(result));
		}

		// Determine the Vulkan format from KTX format
		vk::Format textureFormat;
		bool needsRGBtoRGBAConversion = false;

		if (kTexture->classId == ktxTexture2_c)
		{
			auto* ktx2 = reinterpret_cast<ktxTexture2*>(kTexture);
			textureFormat = static_cast<vk::Format>(ktx2->vkFormat);

			// Check if we need to convert RGB to RGBA
			switch (textureFormat)
			{
				case vk::Format::eR8G8B8Srgb:
					textureFormat = vk::Format::eR8G8B8A8Srgb;
					needsRGBtoRGBAConversion = true;
					CE_LOG_DEBUG("Converting RGB (R8G8B8Srgb) to RGBA (R8G8B8A8Srgb) for compatibility");
					break;

				case vk::Format::eR8G8B8Unorm:
					textureFormat = vk::Format::eR8G8B8A8Unorm;
					needsRGBtoRGBAConversion = true;
					CE_LOG_DEBUG("Converting RGB (R8G8B8Unorm) to RGBA (R8G8B8A8Unorm) for compatibility");
					break;

				case vk::Format::eB8G8R8Srgb:
					textureFormat = vk::Format::eB8G8R8A8Srgb;
					needsRGBtoRGBAConversion = true;
					CE_LOG_DEBUG("Converting RGB (B8G8R8Srgb) to RGBA (B8G8R8A8Srgb) for compatibility");
					break;

				case vk::Format::eB8G8R8Unorm:
					textureFormat = vk::Format::eB8G8R8A8Unorm;
					needsRGBtoRGBAConversion = true;
					CE_LOG_DEBUG("Converting RGB (B8G8R8Unorm) to RGBA (B8G8R8A8Unorm) for compatibility");
					break;

				case vk::Format::eUndefined:
					textureFormat = vk::Format::eR8G8B8A8Unorm;
					break;
			}
		}
		else
		{
			auto* ktx1 = reinterpret_cast<ktxTexture1*>(kTexture);

			switch (ktx1->glInternalformat)
			{
				case 0x1907: // GL_RGB
					textureFormat = vk::Format::eR8G8B8A8Unorm;
					needsRGBtoRGBAConversion = true;
					CE_LOG_DEBUG("Converting KTX1 RGB to RGBA for compatibility");
					break;

				case 0x8C40: // GL_SRGB
				case 0x8C41: // GL_SRGB8
					textureFormat = vk::Format::eR8G8B8A8Srgb;
					needsRGBtoRGBAConversion = true;
					CE_LOG_DEBUG("Converting KTX1 sRGB to RGBA for compatibility");
					break;

				case 0x80E0: // GL_BGR
					textureFormat = vk::Format::eB8G8R8A8Unorm;
					needsRGBtoRGBAConversion = true;
					CE_LOG_DEBUG("Converting KTX1 BGR to BGRA for compatibility");
					break;

				case 0x1908: // GL_RGBA
					textureFormat = vk::Format::eR8G8B8A8Unorm;
					CE_LOG_DEBUG("Converting KTX1 RGBA to RGBA (R8G8B8A8Unorm) for compatibility");
					break;

				case 0x8C42: // GL_SRGB_ALPHA
				case 0x8C43: // GL_SRGB8_ALPHA8
					textureFormat = vk::Format::eR8G8B8A8Srgb;
					CE_LOG_DEBUG("Converting KTX1 RGBA_Alpha to RGBA (R8G8B8A8Srgb) for compatibility");
					break;

				case 0x80E1: // GL_BGRA
					textureFormat = vk::Format::eB8G8R8A8Unorm;
					CE_LOG_DEBUG("Converting KTX1 BGRA to BGRA (B8G8R8A8Unorm) for compatibility");
					break;

				default:
					// Fallback to RGBA
					textureFormat = vk::Format::eR8G8B8A8Unorm;
					CE_LOG_DEBUG("Unknown KTX1 format, defaulting to RGBA (R8G8B8A8Unorm)");
					break;
			}
		}

		_textureImageFormat = textureFormat;

		uint32_t texWidth = kTexture->baseWidth;
		uint32_t texHeight = kTexture->baseHeight;

		if (kTexture->numLevels == 1 && genMipmap)
		{
			_mipLevels = static_cast<uint32_t>(std::floor(std::log2(std::max(texWidth, texHeight)))) + 1;
		}
		else
		{
			_mipLevels = kTexture->numLevels;
		}

		bool hasPreGeneratedMips = (kTexture->numLevels > 1);

		ktx_size_t ktxImageSize = ktxTexture_GetImageSize(kTexture, 0);
		ktx_uint8_t* ktxTextureData = ktxTexture_GetData(kTexture);

		VkBuffer stagingBuffer{};
		VmaAllocation stagingAllocation{};

		if (needsRGBtoRGBAConversion)
		{
			if (hasPreGeneratedMips)
			{

				ktx_size_t totalRGBASize = 0;
				for (uint32_t mipLevel = 0; mipLevel < _mipLevels; mipLevel++)
				{
					uint32_t mipWidth = std::max(1u, texWidth >> mipLevel);
					uint32_t mipHeight = std::max(1u, texHeight >> mipLevel);
					totalRGBASize += static_cast<ktx_size_t>(mipWidth) * static_cast<ktx_size_t>(mipHeight) * 4;
				}

				CE_LOG_DEBUG("Converting all mipmap levels - Buffer Size: " << totalRGBASize << " - Mip Levels: " << _mipLevels);

				createBuffer(totalRGBASize, vk::BufferUsageFlagBits::eTransferSrc, VMA_MEMORY_USAGE_AUTO, VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT, stagingBuffer, stagingAllocation);

				void* data{};
				vmaMapMemory(_allocator, stagingAllocation, &data);
				unsigned char* rgbaData = static_cast<unsigned char*>(data);

				// Convert each mipmap level from RGB to RGBA
				ktx_size_t rgbaOffset = 0;
				for (uint32_t mipLevel = 0; mipLevel < _mipLevels; mipLevel++)
				{
					uint32_t mipWidth = std::max(1u, texWidth >> mipLevel);
					uint32_t mipHeight = std::max(1u, texHeight >> mipLevel);

					ktx_size_t rgbOffset;
					ktxTexture_GetImageOffset(kTexture, mipLevel, 0, 0, &rgbOffset);
					unsigned char* rgbMipData = ktxTextureData + rgbOffset;

					for (size_t i = 0; i < mipWidth * mipHeight; i++)
					{
						rgbaData[rgbaOffset + i * 4 + 0] = rgbMipData[i * 3 + 0]; // R
						rgbaData[rgbaOffset + i * 4 + 1] = rgbMipData[i * 3 + 1]; // G
						rgbaData[rgbaOffset + i * 4 + 2] = rgbMipData[i * 3 + 2]; // B
						rgbaData[rgbaOffset + i * 4 + 3] = 255;                   // A
					}

					rgbaOffset += static_cast<ktx_size_t>(mipWidth) * static_cast<ktx_size_t>(mipHeight) * 4;
				}

				vmaUnmapMemory(_allocator, stagingAllocation);
			}
			else
			{

				ktx_size_t rgbaSize = static_cast<ktx_size_t>(texWidth) * static_cast<ktx_size_t>(texHeight) * 4;

				CE_LOG_DEBUG("Converting base level only - Buffer Size: " << rgbaSize << " - Mip Levels: " << _mipLevels);

				createBuffer(rgbaSize, vk::BufferUsageFlagBits::eTransferSrc, VMA_MEMORY_USAGE_AUTO, VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT, stagingBuffer, stagingAllocation);

				void* data{};
				vmaMapMemory(_allocator, stagingAllocation, &data);

				// Convert RGB to RGBA by adding alpha channel
				unsigned char* rgbaData = static_cast<unsigned char*>(data);
				for (size_t i = 0; i < texWidth * texHeight; i++)
				{
					rgbaData[i * 4 + 0] = ktxTextureData[i * 3 + 0]; // R
					rgbaData[i * 4 + 1] = ktxTextureData[i * 3 + 1]; // G
					rgbaData[i * 4 + 2] = ktxTextureData[i * 3 + 2]; // B
					rgbaData[i * 4 + 3] = 255;                       // A (fully opaque)
				}

				vmaUnmapMemory(_allocator, stagingAllocation);
			}
		}
		else
		{
			// Use data as-is
			ktx_size_t bufferSize = 0;

			if (hasPreGeneratedMips)
			{
				for (uint32_t i = 0; i < _mipLevels; i++)
				{
					bufferSize += ktxTexture_GetImageSize(kTexture, i);
				}
			}
			else
			{
				bufferSize = ktxImageSize;
			}

			CE_LOG_DEBUG("Buffer Size: " << bufferSize << " - " << "Ktx Image Size: " << ktxImageSize << " - " << "Mip Levels: " << _mipLevels);

			createBuffer(bufferSize, vk::BufferUsageFlagBits::eTransferSrc, VMA_MEMORY_USAGE_AUTO, VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT, stagingBuffer, stagingAllocation);

			void* data{};
			vmaMapMemory(_allocator, stagingAllocation, &data);
			memcpy(data, ktxTextureData, bufferSize);
			vmaUnmapMemory(_allocator, stagingAllocation);
		}

		createImage(texWidth, texHeight, _mipLevels, vk::SampleCountFlagBits::e1, textureFormat, vk::ImageTiling::eOptimal, vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled, _textureImage, _textureAllocation);

		if (hasPreGeneratedMips)
		{
			transitionImageLayout(_textureImage, vk::ImageLayout::eUndefined, vk::ImageLayout::eTransferDstOptimal, _mipLevels);
			copyBufferKTXToImage(stagingBuffer, kTexture, texWidth, texHeight, _mipLevels, needsRGBtoRGBAConversion);
			transitionImageLayout(_textureImage, vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eShaderReadOnlyOptimal, _mipLevels);
		}
		else
		{
			transitionImageLayout(_textureImage, vk::ImageLayout::eUndefined, vk::ImageLayout::eTransferDstOptimal, _mipLevels);
			copyBufferToImage(stagingBuffer, _textureImage, texWidth, texHeight);

			if (genMipmap)
			{
				generateMipmaps(_textureImage, textureFormat, texWidth, texHeight, _mipLevels);
			}
			else
			{
				transitionImageLayout(_textureImage, vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eShaderReadOnlyOptimal, _mipLevels);
			}
		}

		ktxTexture_Destroy(kTexture);
		vmaDestroyBuffer(_allocator, stagingBuffer, stagingAllocation);
	}

	void VulkanBuffer::generateMipmaps(VkImage image, vk::Format imageFormat, int32_t texWidth, int32_t texHeight, uint32_t mipLevels)
	{
		// Check if image format supports linear blit-ing
		vk::FormatProperties formatProperties = _physicalDevice->getFormatProperties(imageFormat);

		if (!(formatProperties.optimalTilingFeatures & vk::FormatFeatureFlagBits::eSampledImageFilterLinear))
		{
			throw std::runtime_error("texture image format does not support linear blitting!");
		}

		std::unique_ptr<vk::raii::CommandBuffer> commandBuffer = beginSingleTimeCommands();

		vk::ImageMemoryBarrier barrier{};
		barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
		barrier.dstAccessMask = vk::AccessFlagBits::eTransferRead;
		barrier.oldLayout = vk::ImageLayout::eTransferDstOptimal;
		barrier.newLayout = vk::ImageLayout::eTransferSrcOptimal;
		barrier.srcQueueFamilyIndex = vk::QueueFamilyIgnored;
		barrier.dstQueueFamilyIndex = vk::QueueFamilyIgnored;
		barrier.image = image;
		barrier.subresourceRange.aspectMask = vk::ImageAspectFlagBits::eColor;
		barrier.subresourceRange.baseArrayLayer = 0;
		barrier.subresourceRange.layerCount = 1;
		barrier.subresourceRange.levelCount = 1;

		int32_t mipWidth = texWidth;
		int32_t mipHeight = texHeight;

		for (uint32_t i = 1; i < mipLevels; i++)
		{
			barrier.subresourceRange.baseMipLevel = i - 1;
			barrier.oldLayout = vk::ImageLayout::eTransferDstOptimal;
			barrier.newLayout = vk::ImageLayout::eTransferSrcOptimal;
			barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
			barrier.dstAccessMask = vk::AccessFlagBits::eTransferRead;

			commandBuffer->pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eTransfer, {}, {}, {}, barrier);

			vk::ArrayWrapper1D<vk::Offset3D, 2> offsets, dstOffsets;
			offsets[0] = vk::Offset3D(0, 0, 0);
			offsets[1] = vk::Offset3D(mipWidth, mipHeight, 1);
			dstOffsets[0] = vk::Offset3D(0, 0, 0);
			dstOffsets[1] = vk::Offset3D(mipWidth > 1 ? mipWidth / 2 : 1, mipHeight > 1 ? mipHeight / 2 : 1, 1);
			vk::ImageBlit blit{};
			blit.srcSubresource = vk::ImageSubresourceLayers(vk::ImageAspectFlagBits::eColor, i - 1, 0, 1);
			blit.srcOffsets = offsets;
			blit.dstSubresource = vk::ImageSubresourceLayers(vk::ImageAspectFlagBits::eColor, i, 0, 1);
			blit.dstOffsets = dstOffsets;

			commandBuffer->blitImage(image, vk::ImageLayout::eTransferSrcOptimal, image, vk::ImageLayout::eTransferDstOptimal, { blit }, vk::Filter::eLinear);

			barrier.oldLayout = vk::ImageLayout::eTransferSrcOptimal;
			barrier.newLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
			barrier.srcAccessMask = vk::AccessFlagBits::eTransferRead;
			barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

			commandBuffer->pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eFragmentShader, {}, {}, {}, barrier);

			if (mipWidth > 1)
				mipWidth /= 2;
			if (mipHeight > 1)
				mipHeight /= 2;
		}

		barrier.subresourceRange.baseMipLevel = mipLevels - 1;
		barrier.oldLayout = vk::ImageLayout::eTransferDstOptimal;
		barrier.newLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
		barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
		barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

		commandBuffer->pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eFragmentShader, {}, {}, {}, barrier);

		endSingleTimeCommands(*commandBuffer);

		CE_LOG_INFO("Mip Map generated");
	}

	void VulkanBuffer::createTextureImageView()
	{
		_textureImageView = createImageView(_textureImage, _textureImageFormat, vk::ImageAspectFlagBits::eColor, _mipLevels);
	}

	void VulkanBuffer::createTextureSampler(Filter filter, Filter mipmapFilter, WrapMode wrap)
	{
		vk::PhysicalDeviceProperties properties = _physicalDevice->getProperties();

		vk::Filter vkFilter{};
		switch (filter)
		{
			case Filter::NEAREST: vkFilter = vk::Filter::eNearest; break;
			case Filter::LINEAR:  vkFilter = vk::Filter::eLinear;  break;
		}

		vk::SamplerMipmapMode vkMipmapMode{};
		switch (mipmapFilter)
		{
			case Filter::NEAREST: vkMipmapMode = vk::SamplerMipmapMode::eNearest; break;
			case Filter::LINEAR:  vkMipmapMode = vk::SamplerMipmapMode::eLinear;  break;
		}

		vk::SamplerAddressMode vkWrapMode{};
		switch (wrap)
		{
			case WrapMode::REPEAT:          vkWrapMode = vk::SamplerAddressMode::eRepeat;         break;
			case WrapMode::MIRRORED_REPEAT: vkWrapMode = vk::SamplerAddressMode::eMirroredRepeat; break;
			case WrapMode::CLAMP_TO_EDGE:   vkWrapMode = vk::SamplerAddressMode::eClampToEdge;    break;
			case WrapMode::CLAMP_TO_BORDER: vkWrapMode = vk::SamplerAddressMode::eClampToBorder;  break;
		}

		vk::SamplerCreateInfo samplerInfo{};
		samplerInfo.magFilter = vkFilter;
		samplerInfo.minFilter = vkFilter;
		samplerInfo.mipmapMode = vkMipmapMode;
		samplerInfo.addressModeU = vkWrapMode;
		samplerInfo.addressModeV = vkWrapMode;
		samplerInfo.addressModeW = vkWrapMode;
		samplerInfo.mipLodBias = 0.0f;
		samplerInfo.anisotropyEnable = vk::True;
		samplerInfo.maxAnisotropy = properties.limits.maxSamplerAnisotropy;
		samplerInfo.compareEnable = vk::False;
		samplerInfo.compareOp = vk::CompareOp::eAlways;

		_textureSampler = vk::raii::Sampler(*_logicalDevice, samplerInfo);
	}

	vk::raii::ImageView VulkanBuffer::createImageView(VkImage image, vk::Format format, vk::ImageAspectFlags aspectFlags, uint32_t mipLevels)
	{
		vk::ImageViewCreateInfo viewInfo{};
		viewInfo.image = image;
		viewInfo.viewType = vk::ImageViewType::e2D;
		viewInfo.format = format;
		viewInfo.subresourceRange = { aspectFlags, 0, mipLevels, 0, 1 };

		return vk::raii::ImageView(*_logicalDevice, viewInfo);
	}

	void VulkanBuffer::createImage(uint32_t width, uint32_t height, uint32_t mipLevels, vk::SampleCountFlagBits numSamples, vk::Format format, vk::ImageTiling tiling, vk::ImageUsageFlags usage, VkImage& image, VmaAllocation& allocation)
	{
		vk::ImageCreateInfo imageInfo{};
		imageInfo.imageType = vk::ImageType::e2D;
		imageInfo.format = format;
		imageInfo.extent.width = width;
		imageInfo.extent.height = height;
		imageInfo.extent.depth = 1;
		imageInfo.mipLevels = mipLevels;
		imageInfo.arrayLayers = 1;
		imageInfo.samples = numSamples;
		imageInfo.tiling = tiling;
		imageInfo.usage = usage;
		imageInfo.sharingMode = vk::SharingMode::eExclusive;

		VmaAllocationCreateInfo allocInfo{};
		allocInfo.usage = VMA_MEMORY_USAGE_AUTO;
		allocInfo.flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT;
		allocInfo.priority = 1.0f;

		VkImageCreateInfo vkImageInfo = imageInfo;

		if (vmaCreateImage(_allocator, &vkImageInfo, &allocInfo, &image, &allocation, nullptr) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to create image with VMA!");
		}
	}

	void VulkanBuffer::transitionImageLayout(VkImage image, vk::ImageLayout oldLayout, vk::ImageLayout newLayout, uint32_t mipLevels)
	{
		auto commandBuffer = beginSingleTimeCommands();

		vk::ImageMemoryBarrier barrier{};
		barrier.oldLayout = oldLayout;
		barrier.newLayout = newLayout;
		barrier.image = image;
		barrier.subresourceRange = { vk::ImageAspectFlagBits::eColor, 0, mipLevels, 0, 1 };

		vk::PipelineStageFlags sourceStage;
		vk::PipelineStageFlags destinationStage;

		if (oldLayout == vk::ImageLayout::eUndefined && newLayout == vk::ImageLayout::eTransferDstOptimal)
		{
			barrier.srcAccessMask = {};
			barrier.dstAccessMask = vk::AccessFlagBits::eTransferWrite;

			sourceStage = vk::PipelineStageFlagBits::eTopOfPipe;
			destinationStage = vk::PipelineStageFlagBits::eTransfer;
		}
		else if (oldLayout == vk::ImageLayout::eTransferDstOptimal && newLayout == vk::ImageLayout::eShaderReadOnlyOptimal)
		{
			barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
			barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

			sourceStage = vk::PipelineStageFlagBits::eTransfer;
			destinationStage = vk::PipelineStageFlagBits::eFragmentShader;
		}
		else
		{
			throw std::invalid_argument("unsupported layout transition!");
		}
		commandBuffer->pipelineBarrier(sourceStage, destinationStage, {}, {}, nullptr, barrier);
		endSingleTimeCommands(*commandBuffer);
	}

	void VulkanBuffer::copyBufferToImage(VkBuffer buffer, VkImage image, uint32_t width, uint32_t height)
	{
		std::unique_ptr<vk::raii::CommandBuffer> commandBuffer = beginSingleTimeCommands();
		vk::BufferImageCopy region{};
		region.bufferOffset = 0;
		region.bufferRowLength = 0;
		region.bufferImageHeight = 0;
		region.imageSubresource = { vk::ImageAspectFlagBits::eColor, 0, 0, 1 };
		region.imageOffset.x = 0;
		region.imageOffset.y = 0;
		region.imageOffset.z = 0;
		region.imageExtent.width = width;
		region.imageExtent.height = height;
		region.imageExtent.depth = 1;
		commandBuffer->copyBufferToImage(buffer, image, vk::ImageLayout::eTransferDstOptimal, { region });
		endSingleTimeCommands(*commandBuffer);
	}

	void VulkanBuffer::copyBufferKTXToImage(VkBuffer stagingBuffer, ktxTexture* kTexture, uint32_t texWidth, uint32_t texHeight, uint32_t mipLevels, bool needsRGBtoRGBAConversion)
	{
		std::unique_ptr<vk::raii::CommandBuffer> commandBuffer = beginSingleTimeCommands();

		ktx_size_t offset = 0;

		for (uint32_t mipLevel = 0; mipLevel < mipLevels; mipLevel++)
		{

			if(!needsRGBtoRGBAConversion)
				ktxTexture_GetImageOffset(kTexture, mipLevel, 0, 0, &offset);

			uint32_t mipWidth = std::max(1u, texWidth >> mipLevel);
			uint32_t mipHeight = std::max(1u, texHeight >> mipLevel);

			vk::BufferImageCopy region{};
			region.bufferOffset = offset;
			region.bufferRowLength = 0;
			region.bufferImageHeight = 0;
			region.imageSubresource = { vk::ImageAspectFlagBits::eColor, mipLevel, 0, 1 };
			region.imageOffset.x = 0;
			region.imageOffset.y = 0;
			region.imageOffset.z = 0;
			region.imageExtent.width = mipWidth;
			region.imageExtent.height = mipHeight;
			region.imageExtent.depth = 1;

			commandBuffer->copyBufferToImage(stagingBuffer, _textureImage, vk::ImageLayout::eTransferDstOptimal, region);

			if(needsRGBtoRGBAConversion)
				offset += static_cast<ktx_size_t>(mipWidth) * static_cast<ktx_size_t>(mipHeight) * 4; // 4 bytes per RGBA pixel
		}

		endSingleTimeCommands(*commandBuffer);
	}

	void VulkanBuffer::createBuffer(vk::DeviceSize size, vk::BufferUsageFlags usage, VmaMemoryUsage memoryUsage, VmaAllocationCreateFlags memoryFlags, VkBuffer& buffer, VmaAllocation& allocation)
	{
		vk::BufferCreateInfo bufferInfo{};
		bufferInfo.size = size;
		bufferInfo.usage = usage;
		bufferInfo.sharingMode = vk::SharingMode::eExclusive;

		VmaAllocationCreateInfo allocInfo{};
		allocInfo.usage = memoryUsage;
		allocInfo.flags = memoryFlags;

		VkBufferCreateInfo vkBufferInfo = bufferInfo;

		if (vmaCreateBuffer(_allocator, &vkBufferInfo, &allocInfo, &buffer, &allocation, nullptr) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to create buffer with VMA!");
		}
	}

	std::unique_ptr<vk::raii::CommandBuffer> VulkanBuffer::beginSingleTimeCommands()
	{
		vk::CommandBufferAllocateInfo allocInfo{};
		allocInfo.commandPool = *_commandPool;
		allocInfo.level = vk::CommandBufferLevel::ePrimary;
		allocInfo.commandBufferCount = 1;

		std::unique_ptr<vk::raii::CommandBuffer> commandBuffer = std::make_unique<vk::raii::CommandBuffer>(std::move(vk::raii::CommandBuffers(*_logicalDevice, allocInfo).front()));

		vk::CommandBufferBeginInfo beginInfo{};
		beginInfo.flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit;
		commandBuffer->begin(beginInfo);

		return commandBuffer;
	}

	void VulkanBuffer::endSingleTimeCommands(vk::raii::CommandBuffer& commandBuffer)
	{
		commandBuffer.end();

		vk::SubmitInfo submitInfo{};
		submitInfo.commandBufferCount = 1;
		submitInfo.pCommandBuffers = &*commandBuffer;

		_queue->submit(submitInfo, nullptr);
		_queue->waitIdle();
	}

	void VulkanBuffer::createVertexBuffer(const std::vector<Vertex>& vertices)
	{
		vk::DeviceSize bufferSize = sizeof(vertices[0]) * vertices.size();

		VkBuffer stagingBuffer{};
		VmaAllocation stagingAllocation{};
		createBuffer(bufferSize, vk::BufferUsageFlagBits::eTransferSrc, VMA_MEMORY_USAGE_AUTO, VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT, stagingBuffer, stagingAllocation);

		void* data{};
		vmaMapMemory(_allocator, stagingAllocation, &data);
		memcpy(data, vertices.data(), bufferSize);
		vmaUnmapMemory(_allocator, stagingAllocation);

		createBuffer(bufferSize, vk::BufferUsageFlagBits::eTransferDst | vk::BufferUsageFlagBits::eVertexBuffer, VMA_MEMORY_USAGE_AUTO, VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT, _vertexBuffer, _vertexAllocation);

		copyBuffer(stagingBuffer, _vertexBuffer, bufferSize);

		vmaDestroyBuffer(_allocator, stagingBuffer, stagingAllocation);
	}

	void VulkanBuffer::createIndexBuffer(const std::vector<uint32_t>& indices)
	{
		vk::DeviceSize bufferSize = sizeof(indices[0]) * indices.size();

		VkBuffer stagingBuffer{};
		VmaAllocation stagingAllocation{};
		createBuffer(bufferSize, vk::BufferUsageFlagBits::eTransferSrc, VMA_MEMORY_USAGE_AUTO, VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT, stagingBuffer, stagingAllocation);

		void* data{};
		vmaMapMemory(_allocator, stagingAllocation, &data);
		memcpy(data, indices.data(), bufferSize);
		vmaUnmapMemory(_allocator, stagingAllocation);

		createBuffer(bufferSize, vk::BufferUsageFlagBits::eTransferDst | vk::BufferUsageFlagBits::eIndexBuffer, VMA_MEMORY_USAGE_AUTO, VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT, _indexBuffer, _indexAllocation);

		copyBuffer(stagingBuffer, _indexBuffer, bufferSize);

		vmaDestroyBuffer(_allocator, stagingBuffer, stagingAllocation);
	}

	void VulkanBuffer::createUniformBuffers()
	{
		_uniformBuffers.clear();
		_uniformAllocations.clear();
		_uniformBuffersMapped.clear();

		vk::DeviceSize bufferSize = sizeof(UniformBufferObject);

		for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
		{
			VkBuffer buffer{};
			VmaAllocation allocation{};
			createBuffer(bufferSize, vk::BufferUsageFlagBits::eUniformBuffer, VMA_MEMORY_USAGE_AUTO, VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT, buffer, allocation);

			_uniformBuffers.emplace_back(buffer);
			_uniformAllocations.emplace_back(allocation);

			void* mapped;
			vmaMapMemory(_allocator, allocation, &mapped);
			_uniformBuffersMapped.emplace_back(mapped);
		}
	}

	void VulkanBuffer::updateUniformBuffer(uint32_t currentImage)
	{
		static auto startTime = std::chrono::high_resolution_clock::now();

		auto currentTime = std::chrono::high_resolution_clock::now();
		float time = std::chrono::duration<float>(currentTime - startTime).count() / 3.0f;

		UniformBufferObject ubo{};
		//ubo.model = glm::mat4(1.0f);
		ubo.model = rotate(glm::mat4(1.0f), time * glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f));
		ubo.view = lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
		ubo.proj = glm::perspective(glm::radians(45.0f), static_cast<float>(_swapChainExtent->width) / static_cast<float>(_swapChainExtent->height), 0.1f, 10.0f);
		ubo.proj[1][1] *= -1;

		memcpy(_uniformBuffersMapped[currentImage], &ubo, sizeof(ubo));
	}

	void VulkanBuffer::copyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, vk::DeviceSize size)
	{
		vk::CommandBufferAllocateInfo allocInfo{};
		allocInfo.commandPool = *_commandPool;
		allocInfo.level = vk::CommandBufferLevel::ePrimary;
		allocInfo.commandBufferCount = 1;

		vk::raii::CommandBuffer commandCopyBuffer = std::move(_logicalDevice->allocateCommandBuffers(allocInfo).front());
		vk::CommandBufferBeginInfo beginInfo{};
		beginInfo.flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit;
		commandCopyBuffer.begin(beginInfo);
		commandCopyBuffer.copyBuffer(srcBuffer, dstBuffer, vk::BufferCopy(0, 0, size));
		commandCopyBuffer.end();

		vk::SubmitInfo submitInfo{};
		submitInfo.commandBufferCount = 1;
		submitInfo.pCommandBuffers = &*commandCopyBuffer;

		_queue->submit(submitInfo, nullptr);
		_queue->waitIdle();
	}

	void VulkanBuffer::createDescriptorPool()
	{
		std::array poolSize{
			vk::DescriptorPoolSize(vk::DescriptorType::eUniformBuffer, MAX_FRAMES_IN_FLIGHT),
			vk::DescriptorPoolSize(vk::DescriptorType::eCombinedImageSampler, MAX_FRAMES_IN_FLIGHT)
		};

		vk::DescriptorPoolCreateInfo poolInfo{};
		poolInfo.flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet;
		poolInfo.maxSets = MAX_FRAMES_IN_FLIGHT;
		poolInfo.poolSizeCount = static_cast<uint32_t>(poolSize.size());
		poolInfo.pPoolSizes = poolSize.data();
		_descriptorPool = vk::raii::DescriptorPool(*_logicalDevice, poolInfo);
	}

	void VulkanBuffer::createDescriptorSets(const vk::raii::DescriptorSetLayout& descriptorSetLayout)
	{
		std::vector<vk::DescriptorSetLayout> layouts(MAX_FRAMES_IN_FLIGHT, *descriptorSetLayout);
		vk::DescriptorSetAllocateInfo allocInfo{};
		allocInfo.descriptorPool = _descriptorPool;
		allocInfo.descriptorSetCount = static_cast<uint32_t>(layouts.size());
		allocInfo.pSetLayouts = layouts.data();

		_descriptorSets.clear();
		_descriptorSets = _logicalDevice->allocateDescriptorSets(allocInfo);

		for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
		{
			vk::DescriptorBufferInfo bufferInfo{};
			bufferInfo.buffer = _uniformBuffers[i];
			bufferInfo.offset = 0;
			bufferInfo.range = sizeof(UniformBufferObject);

			vk::DescriptorImageInfo imageInfo{};
			imageInfo.sampler = _textureSampler;
			imageInfo.imageView = _textureImageView;
			imageInfo.imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal;

			std::array<vk::WriteDescriptorSet, 2> descriptorWrites;

			descriptorWrites[0].dstSet = _descriptorSets[i];
			descriptorWrites[0].dstBinding = 0;
			descriptorWrites[0].dstArrayElement = 0;
			descriptorWrites[0].descriptorCount = 1;
			descriptorWrites[0].descriptorType = vk::DescriptorType::eUniformBuffer;
			descriptorWrites[0].pBufferInfo = &bufferInfo;

			if (_textureImage != VK_NULL_HANDLE)
			{
				descriptorWrites[1].dstSet = _descriptorSets[i];
				descriptorWrites[1].dstBinding = 1;
				descriptorWrites[1].dstArrayElement = 0;
				descriptorWrites[1].descriptorCount = 1;
				descriptorWrites[1].descriptorType = vk::DescriptorType::eCombinedImageSampler;
				descriptorWrites[1].pImageInfo = &imageInfo;

				_logicalDevice->updateDescriptorSets(descriptorWrites, {});
			}
			else
			{
				_logicalDevice->updateDescriptorSets({ descriptorWrites[0] }, {});
			}
		}
	}
}