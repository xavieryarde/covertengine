#include "renderer/vulkan/ce_vulkan_memory.hpp"
#include "renderer/vulkan/ce_vulkan_context.hpp"
#include "core/ce_shared.hpp"
#include "core/ce_logger.hpp"
#include <stdexcept>
#include <cstring>
#include <iomanip>

namespace ce::renderer
{

    VulkanAllocator::BufferAllocation::~BufferAllocation()
    {
        cleanup();
    }

    void VulkanAllocator::BufferAllocation::cleanup()
    {
        if (_allocator && _buffer)
            vmaDestroyBuffer(_allocator, _buffer, _allocation);

        _allocator = nullptr;
        _buffer = nullptr;
        _allocation = nullptr;
        _mapped = nullptr;
    }

    void VulkanAllocator::BufferAllocation::moveFrom(BufferAllocation& other)
    {
        _allocator = other._allocator;
        _buffer = other._buffer;
        _allocation = other._allocation;
        _info = other._info;
        _mapped = other._mapped;

        other._allocator = nullptr;
        other._buffer = nullptr;
        other._allocation = nullptr;
        other._mapped = nullptr;
    }

    VulkanAllocator::BufferAllocation::BufferAllocation(BufferAllocation&& other) noexcept
    {
        moveFrom(other);
    }

    VulkanAllocator::BufferAllocation& VulkanAllocator::BufferAllocation::operator=(BufferAllocation&& other) noexcept
    {
        if (this != &other)
        {
            cleanup();
            moveFrom(other);
        }
        return *this;
    }

    VulkanAllocator::ImageAllocation::~ImageAllocation()
    {
        cleanup();
    }

    void VulkanAllocator::ImageAllocation::cleanup()
    {
        if (_allocator && _image)
            vmaDestroyImage(_allocator, _image, _allocation);

        _allocator = nullptr;
        _image = nullptr;
        _allocation = nullptr;
    }

    void VulkanAllocator::ImageAllocation::moveFrom(ImageAllocation& other)
    {
        _allocator = other._allocator;
        _image = other._image;
        _allocation = other._allocation;
        _info = other._info;

        other._allocator = nullptr;
        other._image = nullptr;
        other._allocation = nullptr;
    }

    VulkanAllocator::ImageAllocation::ImageAllocation(ImageAllocation&& other) noexcept
    {
        moveFrom(other);
    }

    VulkanAllocator::ImageAllocation& VulkanAllocator::ImageAllocation::operator=(ImageAllocation&& other) noexcept
    {
        if (this != &other)
        {
            cleanup();
            moveFrom(other);
        }
        return *this;
    }

    VulkanAllocator::~VulkanAllocator()
    {
        if (_allocator)
            vmaDestroyAllocator(_allocator);
    }

    VulkanAllocator::VulkanAllocator(VulkanAllocator&& other) noexcept
        : _allocator(other._allocator)
    {
        other._allocator = nullptr;
    }

    VulkanAllocator& VulkanAllocator::operator=(VulkanAllocator&& other) noexcept
    {
        if (this != &other)
        {
            if (_allocator)
                vmaDestroyAllocator(_allocator);

            _allocator = other._allocator;
            other._allocator = nullptr;
        }
        return *this;
    }

    void VulkanAllocator::init(const VulkanContext& ctx)
    {
        VmaAllocatorCreateInfo ci{};
        ci.instance = *ctx._instance;
        ci.physicalDevice = *ctx._physicalDevice;
        ci.device = *ctx._device;
        ci.vulkanApiVersion = VULKAN_API_VERSION;

        if (vmaCreateAllocator(&ci, &_allocator) != VK_SUCCESS)
            throw std::runtime_error("Failed to create VMA allocator");
    }

    VulkanAllocator::BufferAllocation VulkanAllocator::createBuffer(vk::DeviceSize size, vk::BufferUsageFlags usage, VmaMemoryUsage memUsage, VmaAllocationCreateFlags allocFlags, const std::string& name)
    {
        vk::BufferCreateInfo bci{};
        bci.size = size;
        bci.usage = usage;
        bci.sharingMode = vk::SharingMode::eExclusive;

        VmaAllocationCreateInfo aci{};
        aci.usage = memUsage;
        aci.flags = allocFlags;

        BufferAllocation result;

        VkBufferCreateInfo vkBci = bci;

        if (vmaCreateBuffer(_allocator, &vkBci, &aci, &result._buffer, &result._allocation, &result._info) != VK_SUCCESS)
        {
            throw std::runtime_error("VMA: failed to create buffer");
        }

        result._allocator = _allocator;

        if (!name.empty())
            vmaSetAllocationName(_allocator, result._allocation, name.c_str());

        if (allocFlags & VMA_ALLOCATION_CREATE_MAPPED_BIT)
            result._mapped = result._info.pMappedData;

        return result;
    }

    VulkanAllocator::ImageAllocation VulkanAllocator::createImage(uint32_t width, uint32_t height, uint32_t mipLevels, vk::SampleCountFlagBits numSamples, vk::Format format, vk::ImageTiling tiling, vk::ImageUsageFlags usage, VkImage& image, VmaMemoryUsage memUsage, VmaAllocationCreateFlags allocFlags, const std::string& name)
    {

        vk::ImageCreateInfo ici{};
        ici.imageType = vk::ImageType::e2D;
        ici.format = format;
        ici.extent.width = width;
        ici.extent.height = height;
        ici.extent.depth = 1;
        ici.mipLevels = mipLevels;
        ici.arrayLayers = 1;
        ici.samples = numSamples;
        ici.tiling = tiling;
        ici.usage = usage;
        ici.sharingMode = vk::SharingMode::eExclusive;

        VmaAllocationCreateInfo aci{};
        aci.usage = memUsage;
        aci.flags = allocFlags;

        ImageAllocation result;

        VkImageCreateInfo vkIci = ici;

        if (vmaCreateImage(_allocator, &vkIci, &aci, &result._image, &result._allocation, &result._info) != VK_SUCCESS)
        {
            throw std::runtime_error("VMA: failed to create image");
        }

        result._allocator = _allocator;

        if (!name.empty())
            vmaSetAllocationName(_allocator, result._allocation, name.c_str());

        return result;
    }

    void* VulkanAllocator::map(BufferAllocation& alloc)
    {
        void* data = nullptr;
        if (vmaMapMemory(_allocator, alloc._allocation, &data) != VK_SUCCESS)
            throw std::runtime_error("VMA: failed to map memory");

        alloc._mapped = data;
        return data;
    }

    void VulkanAllocator::unmap(BufferAllocation& alloc)
    {
        vmaUnmapMemory(_allocator, alloc._allocation);
        alloc._mapped = nullptr;
    }

    void VulkanAllocator::upload(BufferAllocation& alloc, const void* src, size_t size, size_t offset)
    {
        bool shouldUnmap = (alloc._mapped == nullptr);
        void* dst = alloc._mapped ? alloc._mapped : map(alloc);

        std::memcpy(static_cast<uint8_t*>(dst) + offset, src, size);

        if (shouldUnmap)
            unmap(alloc);
    }

    void VulkanAllocator::flush(BufferAllocation& alloc, vk::DeviceSize offset, vk::DeviceSize size)
    {
        vmaFlushAllocation(_allocator, alloc._allocation, offset, size);
    }

    void VulkanAllocator::printStats() const
    {
        VmaTotalStatistics stats{};
        vmaCalculateStatistics(_allocator, &stats);
        CE_LOG_DEBUG(
            "[VMA] allocationCount: " << stats.total.statistics.allocationCount
            << " | blockCount: " << stats.total.statistics.blockCount
            << " | used: "
            << std::fixed << std::setprecision(2)
            << stats.total.statistics.allocationBytes / (1024.0f * 1024.0f)
            << " MB | unused: "
            << std::fixed << std::setprecision(2)
            << (stats.total.statistics.blockBytes - stats.total.statistics.allocationBytes) / (1024.0f * 1024.0f)
            << " MB\n"
        );
    }

}