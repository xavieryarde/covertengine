#include "ce_vulkan_commandpool.hpp"
#include "ce_vulkan_context.hpp"

namespace ce::renderer
{
    VulkanCommandPool::VulkanCommandPool()
        : _ctx{}
    {
        CE_LOG_DEBUG("Vulkan command pool constructor called");
    }

    VulkanCommandPool::~VulkanCommandPool()
    {
        CE_LOG_DEBUG("Vulkan command pool destructor called");
    }

    void VulkanCommandPool::init(VulkanContext& ctx)
    {
        _ctx = &ctx;
        createCommandPool();
    }

    void VulkanCommandPool::createCommandPool()
    {
        vk::CommandPoolCreateInfo poolInfo{};
        poolInfo.flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer;
        poolInfo.queueFamilyIndex = *_ctx->_queueFamilyIndices._graphicsFamily;

        _ctx->_commandPool = vk::raii::CommandPool(_ctx->_device, poolInfo);
    }

    void VulkanCommandPool::createCommandBuffer()
    {
        _ctx->_commandBuffers.clear();
        vk::CommandBufferAllocateInfo allocInfo{};
        allocInfo.commandPool = _ctx->_commandPool;
        allocInfo.level = vk::CommandBufferLevel::ePrimary;
        allocInfo.commandBufferCount = MAX_FRAMES_IN_FLIGHT;

        _ctx->_commandBuffers = vk::raii::CommandBuffers(_ctx->_device, allocInfo);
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

        _ctx->_commandBuffers[_ctx->_currentFrame].pipelineBarrier2(dependency_info);
    }

    void VulkanCommandPool::recordCommandBuffer(uint32_t imageIndex)
    {
        _ctx->_commandBuffers[_ctx->_currentFrame].begin({});
        // Before starting rendering, transition the swapchain image to COLOR_ATTACHMENT_OPTIMAL
        transition_image_layout(
            (_ctx->_swapChainImages)[imageIndex],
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
            _ctx->_colorImage.image(),
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eColorAttachmentOptimal,
            vk::AccessFlagBits2::eColorAttachmentWrite,
            vk::AccessFlagBits2::eColorAttachmentWrite,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::ImageAspectFlagBits::eColor);
        // Transition the depth image to DEPTH_ATTACHMENT_OPTIMAL
        transition_image_layout(
            _ctx->_depthImage.image(),
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eDepthAttachmentOptimal,
            vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
            vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
            vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
            vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
            vk::ImageAspectFlagBits::eDepth);

        vk::ClearValue clearColor = _ctx->_clearColor;
        vk::ClearValue clearDepth = vk::ClearDepthStencilValue(1.0f, 0);


        vk::RenderingAttachmentInfo colorAttachmentInfo{};
        colorAttachmentInfo.imageView = _ctx->_colorImageView;
        colorAttachmentInfo.imageLayout = vk::ImageLayout::eColorAttachmentOptimal;
        colorAttachmentInfo.resolveMode = vk::ResolveModeFlagBits::eAverage;
        colorAttachmentInfo.resolveImageView = (_ctx->_swapChainImageViews)[imageIndex];
        colorAttachmentInfo.resolveImageLayout = vk::ImageLayout::eColorAttachmentOptimal;
        colorAttachmentInfo.loadOp = vk::AttachmentLoadOp::eClear;
        colorAttachmentInfo.storeOp = vk::AttachmentStoreOp::eStore;
        colorAttachmentInfo.clearValue = clearColor;

        vk::RenderingAttachmentInfo depthAttachmentInfo{};
        depthAttachmentInfo.imageView = _ctx->_depthImageView;
        depthAttachmentInfo.imageLayout = vk::ImageLayout::eDepthAttachmentOptimal;
        depthAttachmentInfo.loadOp = vk::AttachmentLoadOp::eClear;
        depthAttachmentInfo.storeOp = vk::AttachmentStoreOp::eDontCare;
        depthAttachmentInfo.clearValue = clearDepth;

        vk::RenderingInfo renderingInfo{};
        renderingInfo.renderArea.offset.x = 0;
        renderingInfo.renderArea.offset.y = 0;
        renderingInfo.renderArea.extent = _ctx->_swapChainExtent;
        renderingInfo.layerCount = 1;
        renderingInfo.colorAttachmentCount = 1;
        renderingInfo.pColorAttachments = &colorAttachmentInfo;
        renderingInfo.pDepthAttachment = &depthAttachmentInfo;

        _ctx->_commandBuffers[_ctx->_currentFrame].beginRendering(renderingInfo);
        _ctx->_commandBuffers[_ctx->_currentFrame].bindPipeline(vk::PipelineBindPoint::eGraphics, *_ctx->_graphicsPipeline);
        _ctx->_commandBuffers[_ctx->_currentFrame].setViewport(0, vk::Viewport(0.0f, 0.0f, static_cast<float>(_ctx->_swapChainExtent.width), static_cast<float>(_ctx->_swapChainExtent.height), 0.0f, 1.0f));
        _ctx->_commandBuffers[_ctx->_currentFrame].setScissor(0, vk::Rect2D(vk::Offset2D(0, 0), *_ctx->_swapChainExtent));

        if (_ctx->_vertexBuffer.buffer() != VK_NULL_HANDLE)
        {
            vk::Buffer vkVertexBuffer = _ctx->_vertexBuffer.buffer();
            _ctx->_commandBuffers[_ctx->_currentFrame].bindVertexBuffers(0, vkVertexBuffer, { 0 });
        }

        if (!_ctx->_descriptorSets.empty() && _ctx->_pipelineLayout != VK_NULL_HANDLE)
        {
            _ctx->_commandBuffers[_ctx->_currentFrame].bindDescriptorSets(vk::PipelineBindPoint::eGraphics, *_ctx->_pipelineLayout, 0, *_ctx->_descriptorSets[_ctx->_currentFrame], nullptr);
        }

        if (_ctx->_indexBuffer.buffer() != VK_NULL_HANDLE && _ctx->_indexCount > 0)
        {
            vk::Buffer vkIndexBuffer = _ctx->_indexBuffer.buffer();
            _ctx->_commandBuffers[_ctx->_currentFrame].bindIndexBuffer(vkIndexBuffer, 0, vk::IndexType::eUint32);
            _ctx->_commandBuffers[_ctx->_currentFrame].drawIndexed(_ctx->_indexCount, 1, 0, 0, 0);
        }
        else if (_ctx->_vertexCount > 0)
        {
            _ctx->_commandBuffers[_ctx->_currentFrame].draw(_ctx->_vertexCount, 1, 0, 0);
        }

        _ctx->_commandBuffers[_ctx->_currentFrame].endRendering();
        // After rendering, transition the swapchain image to PRESENT_SRC
        transition_image_layout(
            (_ctx->_swapChainImages)[imageIndex],
            vk::ImageLayout::eColorAttachmentOptimal,
            vk::ImageLayout::ePresentSrcKHR,
            vk::AccessFlagBits2::eColorAttachmentWrite,                 // srcAccessMask
            {},                                                         // dstAccessMask
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,         // srcStage
            vk::PipelineStageFlagBits2::eBottomOfPipe,                  // dstStage
            vk::ImageAspectFlagBits::eColor
        );
        _ctx->_commandBuffers[_ctx->_currentFrame].end();
    }

    void VulkanCommandPool::recordMultiObjectCommandBuffer(uint32_t imageIndex, const std::vector<DrawObjectData>& objects)
    {
        _ctx->_commandBuffers[_ctx->_currentFrame].begin({});

        // Transition swapchain image to COLOR_ATTACHMENT_OPTIMAL
        transition_image_layout(
            (_ctx->_swapChainImages)[imageIndex],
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
            _ctx->_colorImage.image(),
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
            _ctx->_depthImage.image(),
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eDepthAttachmentOptimal,
            vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
            vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
            vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
            vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
            vk::ImageAspectFlagBits::eDepth
        );

        vk::ClearValue clearColor = _ctx->_clearColor;
        vk::ClearValue clearDepth = vk::ClearDepthStencilValue(1.0f, 0);

        vk::RenderingAttachmentInfo colorAttachmentInfo{};
        colorAttachmentInfo.imageView = _ctx->_colorImageView;
        colorAttachmentInfo.imageLayout = vk::ImageLayout::eColorAttachmentOptimal;
        colorAttachmentInfo.resolveMode = vk::ResolveModeFlagBits::eAverage;
        colorAttachmentInfo.resolveImageView = (_ctx->_swapChainImageViews)[imageIndex];
        colorAttachmentInfo.resolveImageLayout = vk::ImageLayout::eColorAttachmentOptimal;
        colorAttachmentInfo.loadOp = vk::AttachmentLoadOp::eClear;
        colorAttachmentInfo.storeOp = vk::AttachmentStoreOp::eStore;
        colorAttachmentInfo.clearValue = clearColor;

        vk::RenderingAttachmentInfo depthAttachmentInfo{};
        depthAttachmentInfo.imageView = _ctx->_depthImageView;
        depthAttachmentInfo.imageLayout = vk::ImageLayout::eDepthAttachmentOptimal;
        depthAttachmentInfo.loadOp = vk::AttachmentLoadOp::eClear;
        depthAttachmentInfo.storeOp = vk::AttachmentStoreOp::eDontCare;
        depthAttachmentInfo.clearValue = clearDepth;

        vk::RenderingInfo renderingInfo{};
        renderingInfo.renderArea.offset.x = 0;
        renderingInfo.renderArea.offset.y = 0;
        renderingInfo.renderArea.extent = _ctx->_swapChainExtent;
        renderingInfo.layerCount = 1;
        renderingInfo.colorAttachmentCount = 1;
        renderingInfo.pColorAttachments = &colorAttachmentInfo;
        renderingInfo.pDepthAttachment = &depthAttachmentInfo;

        _ctx->_commandBuffers[_ctx->_currentFrame].beginRendering(renderingInfo);
        _ctx->_commandBuffers[_ctx->_currentFrame].setViewport(0, vk::Viewport(0.0f, 0.0f, static_cast<float>(_ctx->_swapChainExtent.width), static_cast<float>(_ctx->_swapChainExtent.height), 0.0f, 1.0f));
        _ctx->_commandBuffers[_ctx->_currentFrame].setScissor(0, vk::Rect2D(vk::Offset2D(0, 0), _ctx->_swapChainExtent));

        // Draw each object with its own pipeline
        for (const auto& obj : objects)
        {
            if (obj.pipeline)
            {
                _ctx->_commandBuffers[_ctx->_currentFrame].bindPipeline(vk::PipelineBindPoint::eGraphics, **obj.pipeline);
            }

            if (obj.vertexBuffer != VK_NULL_HANDLE)
            {
                vk::Buffer vkVertexBuffer = obj.vertexBuffer;
                _ctx->_commandBuffers[_ctx->_currentFrame].bindVertexBuffers(0, vkVertexBuffer, { 0 });
            }

            if (obj.descriptorSet && obj.pipelineLayout)
            {
                _ctx->_commandBuffers[_ctx->_currentFrame].bindDescriptorSets(vk::PipelineBindPoint::eGraphics, **obj.pipelineLayout, 0, **obj.descriptorSet, nullptr);
            }

            // Push constants (if present)
            if (obj.pushConstantData && obj.pushConstantSize > 0 && obj.pipelineLayout)
            {
                _ctx->_commandBuffers[_ctx->_currentFrame].pushConstants(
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
                _ctx->_commandBuffers[_ctx->_currentFrame].bindIndexBuffer(vkIndexBuffer, 0, vk::IndexType::eUint32);
                _ctx->_commandBuffers[_ctx->_currentFrame].drawIndexed(obj.indexCount, 1, 0, 0, 0);
            }
            else if (obj.vertexCount > 0)
            {
                _ctx->_commandBuffers[_ctx->_currentFrame].draw(obj.vertexCount, 1, 0, 0);
            }
        }

        _ctx->_commandBuffers[_ctx->_currentFrame].endRendering();

        // Transition swapchain image to PRESENT_SRC
        transition_image_layout(
            (_ctx->_swapChainImages)[imageIndex],
            vk::ImageLayout::eColorAttachmentOptimal,
            vk::ImageLayout::ePresentSrcKHR,
            vk::AccessFlagBits2::eColorAttachmentWrite,
            {},
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::PipelineStageFlagBits2::eBottomOfPipe,
            vk::ImageAspectFlagBits::eColor
        );

        _ctx->_commandBuffers[_ctx->_currentFrame].end();
    }
}