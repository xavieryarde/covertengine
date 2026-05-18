#pragma once

#include "core/ce_logger.hpp"
#include "core/ce_shared.hpp"
#include <vulkan/vulkan_raii.hpp>
#include <vector>
#include <array>
#include <functional>

namespace ce::renderer
{
	/**
	 * @brief Data required to draw a single render object.
	 */
	struct DrawObjectData
	{
		VkBuffer vertexBuffer = VK_NULL_HANDLE;
		uint32_t vertexCount = 0;
		VkBuffer indexBuffer = VK_NULL_HANDLE;
		uint32_t indexCount = 0;
		const vk::raii::Pipeline* pipeline = nullptr;
		const vk::raii::PipelineLayout* pipelineLayout = nullptr;
		const vk::raii::DescriptorSet* descriptorSet = nullptr;
		const void* pushConstantData = nullptr;      ///< Push constant data pointer
		uint32_t pushConstantSize = 0;                ///< Size of push constant data
		vk::ShaderStageFlags pushConstantStages{};    ///< Stages that use push constants
	};

	class VulkanCommandPool
	{
	public:

		/**
		 * @brief Default constructor that initializes a VulkanCommandPool instance.
		 */
		VulkanCommandPool();

		/**
		 * @brief Destroys the VulkanCommandPool object and cleans up resources.
		 */
		~VulkanCommandPool();

		// Delete copy and move constructors and assignment operators to prevent copying or moving
		VulkanCommandPool(const VulkanCommandPool&) = delete;
		VulkanCommandPool& operator=(const VulkanCommandPool&) = delete;
		VulkanCommandPool(VulkanCommandPool&&) = delete;
		VulkanCommandPool& operator=(VulkanCommandPool&&) = delete;

		/**
		 * @brief Initializes the Vulkan command pool.
		 * @param colorImage Pointer to the MSAA color image.
		 * @param colorImageView Reference to the MSAA color image view.
		 * @param depthImage Pointer to the depth image.
		 * @param depthImageView Reference to the depth image view.
		 * @param logicalDevice Reference to a Vulkan logical device.
		 * @param queueIndex Index of the queue to use when creating the resource.
		 * @param swapChainImages Vector of Vulkan image views representing the swapchain images.
		 * @param swapChainExtent The extent (width and height) of the swapchain images.
		 * @param swapChainImageViews Vector of Vulkan image views representing the swapchain image views.
		 * @param graphicsPipeline Reference to a Vulkan graphics pipeline.
		 */
		void init(const VkImage& colorImage, const vk::raii::ImageView& colorImageView, const VkImage& depthImage, const vk::raii::ImageView& depthImageView, const vk::raii::Device& logicalDevice, const uint32_t& queueIndex, const std::vector<vk::Image>& swapChainImages, const vk::Extent2D& swapChainExtent, const std::vector<vk::raii::ImageView>& swapChainImageViews, const vk::raii::Pipeline& graphicsPipeline);

		/**
		 * @brief Records commands into a command buffer for the specified image index.
		 * @param imageIndex The index of the image (for example, a swapchain image) for which to record the command buffer.
		 */
		void recordCommandBuffer(uint32_t imageIndex);

		/**
		 * @brief Records commands for multiple objects into a command buffer.
		 * @param imageIndex The swapchain image index.
		 * @param objects Vector of objects to draw, each with its own pipeline and buffers.
		 */
		void recordMultiObjectCommandBuffer(uint32_t imageIndex, const std::vector<DrawObjectData>& objects);

		/**
		 * @brief Creates a command buffer.
		 */
		void createCommandBuffer();

		/**
		 * @brief Retrieves the command pool.
		 * @return Reference to the Vulkan command pool.
		 */
		inline const vk::raii::CommandPool& getCommandPool() const { return _commandPool; }

		/**
		 * @brief Retrieves the command buffer.
		 * @return Reference to the Vulkan command buffer.
		 */
		inline std::vector<vk::raii::CommandBuffer>& getCommandBuffers() { return _commandBuffers; }

		/**
		 * @brief Retrieves the current frame index.
		 * @return Reference to the current frame index.
		 */
		inline uint32_t& getCurrentFrame() { return _currentFrame; }

		/**
		 * @brief Sets the internal RGBA clear color used for clearing operations.
		 * @param r Red component of the clear color (typically 0.0 to 1.0).
		 * @param g Green component of the clear color (typically 0.0 to 1.0).
		 * @param b Blue component of the clear color (typically 0.0 to 1.0).
		 * @param a Alpha (opacity) component of the clear color (typically 0.0 to 1.0).
		 */
		inline void setClearColor(float r, float g, float b, float a)
		{
			_clearColor = vk::ClearColorValue(std::array<float, 4>{ r, g, b, a });
		}

		/**
		 * @brief Sets the vertex buffer and vertex count for rendering.
		 * @param vertexBuffer VkBuffer handle to the vertex buffer.
		 * @param vertexCount Number of vertices in the buffer.
		 */
		inline void setVertexBuffer(VkBuffer vertexBuffer, uint32_t vertexCount) { _vertexBuffer = vertexBuffer; _vertexCount = vertexCount; }

		/**
		 * @brief Sets the index buffer and index count for rendering.
		 * @param indexBuffer VkBuffer handle to the index buffer.
		 * @param indexCount Number of indices in the buffer.
		 */
		inline void setIndexBuffer(VkBuffer indexBuffer, uint32_t indexCount) { _indexBuffer = indexBuffer; _indexCount = indexCount; }

		/**
		 * @brief Sets the descriptor sets and pipeline layout for binding during rendering.
		 * @param descriptorSets Vector of descriptor sets to bind.
		 * @param pipelineLayout Reference to the pipeline layout associated with the descriptor sets.
		 */
		inline void setDescriptorSets(const std::vector<vk::raii::DescriptorSet>& descriptorSets, const vk::raii::PipelineLayout& pipelineLayout) { _descriptorSets = &descriptorSets; _pipelineLayout = &pipelineLayout; }

	private:

		/**
		 * @brief Creates a command pool.
		 */
		void createCommandPool();

		/**
		 * @brief Transitions an image's layout for synchronization during rendering operations.
		 *
		 * This function performs a memory barrier to safely transition an image from one layout
		 * to another, ensuring proper synchronization between pipeline stages.
		 *
		 * @param image The Vulkan image whose layout will be transitioned.
		 * @param old_layout The current layout of the image before the transition.
		 * @param new_layout The target layout for the image after the transition.
		 * @param src_access_mask Memory access types that must complete before the transition (source synchronization).
		 * @param dst_access_mask Memory access types that will be available after the transition (destination synchronization).
		 * @param src_stage_mask Pipeline stages that must complete before the transition.
		 * @param dst_stage_mask Pipeline stages that will wait for the transition to complete.
		 * @param image_aspect_flags Specifies which aspects of the image are affected (e.g., color, depth, stencil).
		 */
		void transition_image_layout(
			vk::Image image,
			vk::ImageLayout old_layout,
			vk::ImageLayout new_layout,
			vk::AccessFlags2 src_access_mask,
			vk::AccessFlags2 dst_access_mask,
			vk::PipelineStageFlags2 src_stage_mask,
			vk::PipelineStageFlags2 dst_stage_mask,
			vk::ImageAspectFlags image_aspect_flags
		);

	private:

		// Reference Variables
		const VkImage* _colorImage;								   ///< Pointer to the color image resource
		const vk::raii::ImageView* _colorImageView;				   ///< Pointer to the color image view
		const VkImage* _depthImage;								   ///< Pointer to the depth image resource
		const vk::raii::ImageView* _depthImageView;				   ///< Pointer to the depth image view
		const vk::raii::Device* _logicalDevice;                    ///< Pointer to the logical device
		const uint32_t* _queueIndex;                               ///< Pointer to the queue family index
		const std::vector<vk::Image>* _swapChainImages;            ///< Pointer to swapchain images
		const vk::Extent2D* _swapChainExtent;                      ///< Pointer to swapchain extent
		const std::vector<vk::raii::ImageView>* _swapChainImageViews;  ///< Pointer to swapchain image views
		const vk::raii::PipelineLayout* _pipelineLayout;           ///< Pointer to the pipeline layout
		const vk::raii::Pipeline* _graphicsPipeline;               ///< Pointer to the graphics pipeline
		VkBuffer _vertexBuffer;                                    ///< VkBuffer handle to vertex buffer
		VkBuffer _indexBuffer;                                     ///< VkBuffer handle to index buffer
		const std::vector<vk::raii::DescriptorSet>* _descriptorSets;  ///< Pointer to descriptor sets

		vk::raii::CommandPool _commandPool;                        ///< Command pool for allocating command buffers
		std::vector<vk::raii::CommandBuffer> _commandBuffers;      ///< Command buffers for recording draw commands
		uint32_t _currentFrame = 0;                                ///< Index of the current frame being processed
		vk::ClearColorValue _clearColor;                           ///< Clear color for framebuffer clearing
		uint32_t _vertexCount = 0;                                 ///< Number of vertices to draw
		uint32_t _indexCount = 0;                                  ///< Number of indices to draw

	};
}