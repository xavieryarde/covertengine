#include "renderer/vulkan/ce_vulkan_commandpool.hpp"

namespace ce::renderer
{
    VulkanCommandPool::VulkanCommandPool()
        : _colorImage{ nullptr }
        , _colorImageView{ nullptr }
        , _depthImage{ nullptr }
        , _depthImageView{ nullptr }
        , _logicalDevice{ nullptr }
        , _queueIndex{ nullptr }
        , _swapChainImages{ nullptr }
        , _swapChainExtent{ nullptr }
        , _swapChainImageViews{ nullptr }
        , _pipelineLayout{ nullptr }
        , _graphicsPipeline{ nullptr }
        , _vertexBuffer{ VK_NULL_HANDLE }
        , _indexBuffer{ VK_NULL_HANDLE }
        , _descriptorSets{ nullptr }
        , _commandPool{ nullptr }
        , _commandBuffers{}
        , _clearColor{ vk::ClearColorValue(std::array<float, 4>{0.0f, 0.0f, 0.0f, 1.0f}) }
    {
        CE_LOG_DEBUG("Vulkan command pool constructor called");
    }

    VulkanCommandPool::~VulkanCommandPool()
    {
        CE_LOG_DEBUG("Vulkan command pool destructor called");
    }

    void VulkanCommandPool::init(const VkImage& colorImage, const vk::raii::ImageView& colorImageView, const VkImage& depthImage, const vk::raii::ImageView& depthImageView, const vk::raii::Device& logicalDevice, const uint32_t& queueIndex, const std::vector<vk::Image>& swapChainImages, const vk::Extent2D& swapChainExtent, const std::vector<vk::raii::ImageView>& swapChainImageViews, const vk::raii::Pipeline& graphicsPipeline)
    {
        _colorImage = &colorImage;
        _colorImageView = &colorImageView;
        _depthImage = &depthImage;
        _depthImageView = &depthImageView;
        _logicalDevice = &logicalDevice;
        _queueIndex = &queueIndex;
        _swapChainImages = &swapChainImages;
        _swapChainExtent = &swapChainExtent;
        _swapChainImageViews = &swapChainImageViews;
        _graphicsPipeline = &graphicsPipeline;
        createCommandPool();
    }

    void VulkanCommandPool::createCommandPool()
    {
        vk::CommandPoolCreateInfo poolInfo{};
        poolInfo.flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer;
        poolInfo.queueFamilyIndex = *_queueIndex;

        _commandPool = vk::raii::CommandPool(*_logicalDevice, poolInfo);
    }

    void VulkanCommandPool::createCommandBuffer()
    {
        _commandBuffers.clear();
        vk::CommandBufferAllocateInfo allocInfo{};
        allocInfo.commandPool = _commandPool;
        allocInfo.level = vk::CommandBufferLevel::ePrimary;
        allocInfo.commandBufferCount = MAX_FRAMES_IN_FLIGHT;

        _commandBuffers = vk::raii::CommandBuffers(*_logicalDevice, allocInfo);
    }

    void VulkanCommandPool::transition_image_layout(
        vk::Image image,
        vk::ImageLayout old_layout,
        vk::ImageLayout new_layout,
        vk::AccessFlags2 src_access_mask,
        vk::AccessFlags2 dst_access_mask,
        vk::PipelineStageFlags2 src_stage_mask,
        vk::PipelineStageFlags2 dst_stage_mask,
        vk::ImageAspectFlags image_aspect_flags
    )
    {
        vk::ImageMemoryBarrier2 barrier{};
        barrier.srcStageMask = src_stage_mask;
        barrier.srcAccessMask = src_access_mask;
        barrier.dstStageMask = dst_stage_mask;
        barrier.dstAccessMask = dst_access_mask;
        barrier.oldLayout = old_layout;
        barrier.newLayout = new_layout;
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.image = image;

        vk::ImageSubresourceRange subresourceRange{};
        barrier.subresourceRange = {
        subresourceRange.aspectMask = image_aspect_flags,
        subresourceRange.baseMipLevel = 0,
        subresourceRange.levelCount = 1,
        subresourceRange.baseArrayLayer = 0,
        subresourceRange.layerCount = 1
        };

        vk::DependencyInfo dependency_info{};
        dependency_info.dependencyFlags = {};
        dependency_info.imageMemoryBarrierCount = 1;
        dependency_info.pImageMemoryBarriers = &barrier;

        _commandBuffers[_currentFrame].pipelineBarrier2(dependency_info);
    }

    void VulkanCommandPool::recordCommandBuffer(uint32_t imageIndex)
    {
        _commandBuffers[_currentFrame].begin({});
        // Before starting rendering, transition the swapchain image to COLOR_ATTACHMENT_OPTIMAL
        transition_image_layout(
            (*_swapChainImages)[imageIndex],
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eColorAttachmentOptimal,
            {},                                                         // srcAccessMask (no need to wait for previous operations)
            vk::AccessFlagBits2::eColorAttachmentWrite,                 // dstAccessMask
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,         // srcStage
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,         // dstStage
            vk::ImageAspectFlagBits::eColor
        );
        // Transition the multisampled color image to COLOR_ATTACHMENT_OPTIMAL
        transition_image_layout(
            *_colorImage,
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eColorAttachmentOptimal,
            vk::AccessFlagBits2::eColorAttachmentWrite,
            vk::AccessFlagBits2::eColorAttachmentWrite,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::ImageAspectFlagBits::eColor);
        // Transition the depth image to DEPTH_ATTACHMENT_OPTIMAL
        transition_image_layout(
            *_depthImage,
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eDepthAttachmentOptimal,
            vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
            vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
            vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
            vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
            vk::ImageAspectFlagBits::eDepth);

        vk::ClearValue clearColor = _clearColor;
        vk::ClearValue clearDepth = vk::ClearDepthStencilValue(1.0f, 0);


        vk::RenderingAttachmentInfo colorAttachmentInfo{};
        colorAttachmentInfo.imageView = *_colorImageView;
        colorAttachmentInfo.imageLayout = vk::ImageLayout::eColorAttachmentOptimal;
        colorAttachmentInfo.resolveMode = vk::ResolveModeFlagBits::eAverage;
        colorAttachmentInfo.resolveImageView = (*_swapChainImageViews)[imageIndex];
        colorAttachmentInfo.resolveImageLayout = vk::ImageLayout::eColorAttachmentOptimal;
        colorAttachmentInfo.loadOp = vk::AttachmentLoadOp::eClear;
        colorAttachmentInfo.storeOp = vk::AttachmentStoreOp::eStore;
        colorAttachmentInfo.clearValue = clearColor;

        vk::RenderingAttachmentInfo depthAttachmentInfo{};
        depthAttachmentInfo.imageView = *_depthImageView;
        depthAttachmentInfo.imageLayout = vk::ImageLayout::eDepthAttachmentOptimal;
        depthAttachmentInfo.loadOp = vk::AttachmentLoadOp::eClear;
        depthAttachmentInfo.storeOp = vk::AttachmentStoreOp::eDontCare;
        depthAttachmentInfo.clearValue = clearDepth;

        vk::RenderingInfo renderingInfo{};
        renderingInfo.renderArea.offset.x = 0;
        renderingInfo.renderArea.offset.y = 0;
        renderingInfo.renderArea.extent = *_swapChainExtent;
        renderingInfo.layerCount = 1;
        renderingInfo.colorAttachmentCount = 1;
        renderingInfo.pColorAttachments = &colorAttachmentInfo;
        renderingInfo.pDepthAttachment = &depthAttachmentInfo;

        _commandBuffers[_currentFrame].beginRendering(renderingInfo);
        _commandBuffers[_currentFrame].bindPipeline(vk::PipelineBindPoint::eGraphics, *_graphicsPipeline);
        _commandBuffers[_currentFrame].setViewport(0, vk::Viewport(0.0f, 0.0f, static_cast<float>(_swapChainExtent->width), static_cast<float>(_swapChainExtent->height), 0.0f, 1.0f));
        _commandBuffers[_currentFrame].setScissor(0, vk::Rect2D(vk::Offset2D(0, 0), *_swapChainExtent));

        if (_vertexBuffer != VK_NULL_HANDLE)
        {
            vk::Buffer vkVertexBuffer = _vertexBuffer;
            _commandBuffers[_currentFrame].bindVertexBuffers(0, vkVertexBuffer, { 0 });
        }

        if (_descriptorSets && _pipelineLayout)
        {
            _commandBuffers[_currentFrame].bindDescriptorSets(vk::PipelineBindPoint::eGraphics, **_pipelineLayout, 0, *(*_descriptorSets)[_currentFrame], nullptr);
        }

        if (_indexBuffer != VK_NULL_HANDLE && _indexCount > 0)
        {
            vk::Buffer vkIndexBuffer = _indexBuffer;
            _commandBuffers[_currentFrame].bindIndexBuffer(vkIndexBuffer, 0, vk::IndexType::eUint32);
            _commandBuffers[_currentFrame].drawIndexed(_indexCount, 1, 0, 0, 0);
        }
        else if (_vertexCount > 0)
        {
            _commandBuffers[_currentFrame].draw(_vertexCount, 1, 0, 0);
        }

        _commandBuffers[_currentFrame].endRendering();
        // After rendering, transition the swapchain image to PRESENT_SRC
        transition_image_layout(
            (*_swapChainImages)[imageIndex],
            vk::ImageLayout::eColorAttachmentOptimal,
            vk::ImageLayout::ePresentSrcKHR,
            vk::AccessFlagBits2::eColorAttachmentWrite,                 // srcAccessMask
            {},                                                         // dstAccessMask
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,         // srcStage
            vk::PipelineStageFlagBits2::eBottomOfPipe,                  // dstStage
            vk::ImageAspectFlagBits::eColor
        );
        _commandBuffers[_currentFrame].end();
    }

    void VulkanCommandPool::recordMultiObjectCommandBuffer(uint32_t imageIndex, const std::vector<DrawObjectData>& objects)
    {
        _commandBuffers[_currentFrame].begin({});

        // Transition swapchain image to COLOR_ATTACHMENT_OPTIMAL
        transition_image_layout(
            (*_swapChainImages)[imageIndex],
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eColorAttachmentOptimal,
            {},
            vk::AccessFlagBits2::eColorAttachmentWrite,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::ImageAspectFlagBits::eColor
        );

        // Transition multisampled color image
        transition_image_layout(
            *_colorImage,
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eColorAttachmentOptimal,
            vk::AccessFlagBits2::eColorAttachmentWrite,
            vk::AccessFlagBits2::eColorAttachmentWrite,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::ImageAspectFlagBits::eColor
        );

        // Transition depth image
        transition_image_layout(
            *_depthImage,
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eDepthAttachmentOptimal,
            vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
            vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
            vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
            vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
            vk::ImageAspectFlagBits::eDepth
        );

        vk::ClearValue clearColor = _clearColor;
        vk::ClearValue clearDepth = vk::ClearDepthStencilValue(1.0f, 0);

        vk::RenderingAttachmentInfo colorAttachmentInfo{};
        colorAttachmentInfo.imageView = *_colorImageView;
        colorAttachmentInfo.imageLayout = vk::ImageLayout::eColorAttachmentOptimal;
        colorAttachmentInfo.resolveMode = vk::ResolveModeFlagBits::eAverage;
        colorAttachmentInfo.resolveImageView = (*_swapChainImageViews)[imageIndex];
        colorAttachmentInfo.resolveImageLayout = vk::ImageLayout::eColorAttachmentOptimal;
        colorAttachmentInfo.loadOp = vk::AttachmentLoadOp::eClear;
        colorAttachmentInfo.storeOp = vk::AttachmentStoreOp::eStore;
        colorAttachmentInfo.clearValue = clearColor;

        vk::RenderingAttachmentInfo depthAttachmentInfo{};
        depthAttachmentInfo.imageView = *_depthImageView;
        depthAttachmentInfo.imageLayout = vk::ImageLayout::eDepthAttachmentOptimal;
        depthAttachmentInfo.loadOp = vk::AttachmentLoadOp::eClear;
        depthAttachmentInfo.storeOp = vk::AttachmentStoreOp::eDontCare;
        depthAttachmentInfo.clearValue = clearDepth;

        vk::RenderingInfo renderingInfo{};
        renderingInfo.renderArea.offset.x = 0;
        renderingInfo.renderArea.offset.y = 0;
        renderingInfo.renderArea.extent = *_swapChainExtent;
        renderingInfo.layerCount = 1;
        renderingInfo.colorAttachmentCount = 1;
        renderingInfo.pColorAttachments = &colorAttachmentInfo;
        renderingInfo.pDepthAttachment = &depthAttachmentInfo;

        _commandBuffers[_currentFrame].beginRendering(renderingInfo);
        _commandBuffers[_currentFrame].setViewport(0, vk::Viewport(0.0f, 0.0f, static_cast<float>(_swapChainExtent->width), static_cast<float>(_swapChainExtent->height), 0.0f, 1.0f));
        _commandBuffers[_currentFrame].setScissor(0, vk::Rect2D(vk::Offset2D(0, 0), *_swapChainExtent));

        // Draw each object with its own pipeline
        for (const auto& obj : objects)
        {
            if (obj.pipeline)
            {
                _commandBuffers[_currentFrame].bindPipeline(vk::PipelineBindPoint::eGraphics, **obj.pipeline);
            }

            if (obj.vertexBuffer != VK_NULL_HANDLE)
            {
                vk::Buffer vkVertexBuffer = obj.vertexBuffer;
                _commandBuffers[_currentFrame].bindVertexBuffers(0, vkVertexBuffer, { 0 });
            }

            if (obj.descriptorSet && obj.pipelineLayout)
            {
                _commandBuffers[_currentFrame].bindDescriptorSets(vk::PipelineBindPoint::eGraphics, **obj.pipelineLayout, 0, **obj.descriptorSet, nullptr);
            }

            // Push constants (if present)
            if (obj.pushConstantData && obj.pushConstantSize > 0 && obj.pipelineLayout)
            {
                _commandBuffers[_currentFrame].pushConstants(
                    *obj.pipelineLayout,
                    obj.pushConstantStages,
                    0,  // offset
                    vk::ArrayProxy<const uint8_t>(
                        static_cast<uint32_t>(obj.pushConstantSize),
                        static_cast<const uint8_t*>(obj.pushConstantData)
                    )
                );
            }

            if (obj.indexBuffer != VK_NULL_HANDLE && obj.indexCount > 0)
            {
                vk::Buffer vkIndexBuffer = obj.indexBuffer;
                _commandBuffers[_currentFrame].bindIndexBuffer(vkIndexBuffer, 0, vk::IndexType::eUint32);
                _commandBuffers[_currentFrame].drawIndexed(obj.indexCount, 1, 0, 0, 0);
            }
            else if (obj.vertexCount > 0)
            {
                _commandBuffers[_currentFrame].draw(obj.vertexCount, 1, 0, 0);
            }
        }

        _commandBuffers[_currentFrame].endRendering();

        // Transition swapchain image to PRESENT_SRC
        transition_image_layout(
            (*_swapChainImages)[imageIndex],
            vk::ImageLayout::eColorAttachmentOptimal,
            vk::ImageLayout::ePresentSrcKHR,
            vk::AccessFlagBits2::eColorAttachmentWrite,
            {},
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::PipelineStageFlagBits2::eBottomOfPipe,
            vk::ImageAspectFlagBits::eColor
        );

        _commandBuffers[_currentFrame].end();
    }
}