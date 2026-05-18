#pragma once

#include <vma/vk_mem_alloc.h>
#include <vulkan/vulkan_raii.hpp>
#include <string>

namespace ce::renderer
{
    // Forward Declaration

    class VulkanContext; 

    class VulkanAllocator
    {
    public:
        class BufferAllocation
        {
        public:
            BufferAllocation() = default;
            ~BufferAllocation();

            BufferAllocation(const BufferAllocation&) = delete;
            BufferAllocation& operator=(const BufferAllocation&) = delete;

            BufferAllocation(BufferAllocation&& other) noexcept;
            BufferAllocation& operator=(BufferAllocation&& other) noexcept;

            VkBuffer buffer() const { return _buffer; }
            void* mapped() const { return _mapped; }
            VmaAllocation allocation() const { return _allocation; }

        private:
            friend class VulkanAllocator;

            void cleanup();
            void moveFrom(BufferAllocation& other);

            VmaAllocator _allocator = nullptr;
            VkBuffer _buffer = nullptr;
            VmaAllocation _allocation = nullptr;
            VmaAllocationInfo _info{};
            void* _mapped = nullptr;
        };

        class ImageAllocation
        {
        public:
            ImageAllocation() = default;
            ~ImageAllocation();

            ImageAllocation(const ImageAllocation&) = delete;
            ImageAllocation& operator=(const ImageAllocation&) = delete;

            ImageAllocation(ImageAllocation&& other) noexcept;
            ImageAllocation& operator=(ImageAllocation&& other) noexcept;

            VkImage image() const { return _image; }
            VmaAllocation allocation() const { return _allocation; }

        private:
            friend class VulkanAllocator;

            void cleanup();
            void moveFrom(ImageAllocation& other);

            VmaAllocator _allocator = nullptr;
            VkImage _image = nullptr;
            VmaAllocation _allocation = nullptr;
            VmaAllocationInfo _info{};
        };

        VulkanAllocator() = default;
        ~VulkanAllocator();

        VulkanAllocator(const VulkanAllocator&) = delete;
        VulkanAllocator& operator=(const VulkanAllocator&) = delete;

        VulkanAllocator(VulkanAllocator&& other) noexcept;
        VulkanAllocator& operator=(VulkanAllocator&& other) noexcept;

        void init(const VulkanContext& ctx);

        BufferAllocation createBuffer(vk::DeviceSize size, vk::BufferUsageFlags usage, VmaMemoryUsage memUsage, VmaAllocationCreateFlags allocFlags, const std::string& name = "");

        ImageAllocation createImage(uint32_t width, uint32_t height, uint32_t mipLevels, vk::SampleCountFlagBits numSamples, vk::Format format, vk::ImageTiling tiling, vk::ImageUsageFlags usage, VkImage& image, VmaMemoryUsage memUsage = VMA_MEMORY_USAGE_AUTO, VmaAllocationCreateFlags allocFlags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT, const std::string& name = "");

        void* map(BufferAllocation& alloc);
        void unmap(BufferAllocation& alloc);
        void upload(BufferAllocation& alloc, const void* src, size_t size, size_t offset = 0);
        void flush(BufferAllocation& alloc, vk::DeviceSize offset = 0, vk::DeviceSize size = VK_WHOLE_SIZE);

        void printStats() const;

        VmaAllocator handle() const noexcept { return _allocator; }

    private:
        VmaAllocator _allocator = nullptr;
    };
}