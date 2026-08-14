#pragma once

#include "ce/ce_logger.hpp"
#include "renderer/ce_renderer.hpp"
#include "ce_vulkan_utils.hpp"
#include "ce_vulkan_context.hpp"
#include "ce_vulkan_device.hpp"
#include "ce_vulkan_swapchain.hpp"
#include "ce_vulkan_pipeline.hpp"
#include "ce_vulkan_commandpool.hpp"
#include "ce_vulkan_buffer.hpp"
#include "ce_vulkan_synchronization.hpp"
#include "SDL3/SDL_vulkan.h"
#include <tiny_obj_loader.h>
#include <tiny_gltf.h>
#include <vulkan/vulkan_raii.hpp>
#include <vector>
#include <string>
#include <unordered_map>

namespace ce::platform
{
	class Window;
}

namespace ce::renderer
{
	class VulkanContext;

	class VulkanRenderer final : public Renderer
	{
	public:

		/**
		 * @brief Constructs the Vulkan renderer bound to a platform window.
		 * @param window Non-owning pointer to the platform window. Must outlive the renderer.
		 */
		explicit VulkanRenderer(ce::platform::Window* window);

		/**
		 * @brief Destructor to clean up resources.
		 */
		~VulkanRenderer() override;

		// ----------------------------------------------------------------
		// Lifecycle
		// ----------------------------------------------------------------

		void init(const RendererConfig& config = {}) override;
		void cleanUp() override;
		void drawFrame() override;
		void recreateSwapChain() override;
		void createCommandBuffers() override;

		inline void setFramebufferResized(bool resized) override { _framebufferResized = resized; }

		// ----------------------------------------------------------------
		// Render objects
		// ----------------------------------------------------------------

		size_t createRenderObject() override;
		void destroyRenderObject(size_t id) override;
		void finalizeRenderObject(size_t id) override;

		// ----------------------------------------------------------------
		// Shaders
		// ----------------------------------------------------------------

		void loadShader(size_t id, const std::string& shaderPath, const MaterialSettings& settings = {}) override;
		void loadShader(size_t id, const std::string& vertexPath, const std::string& fragmentPath, const MaterialSettings& settings = {}) override;

		// ----------------------------------------------------------------
		// Vertex / index data
		// ----------------------------------------------------------------

		void setVertexFormat(size_t id, const VertexFormat& format) override;
		void setVerticesRaw(size_t id, const void* vertexData, uint32_t vertexCount) override;
		void setIndices(size_t id, const std::vector<uint32_t>& indices) override;

		// ----------------------------------------------------------------
		// Push constants / UBOs / textures
		// ----------------------------------------------------------------

		void configurePushConstants(size_t id, ShaderStageFlags stages, uint32_t offset, uint32_t size) override;
		void setPushConstants(size_t id, uint32_t offset, uint32_t size, const void* data) override;

		void registerUBO(size_t id, uint32_t binding, size_t size, ShaderStageFlags stages, const std::string& name = "", bool isStatic = false) override;
		void updateUBO(size_t id, uint32_t binding, const void* data) override;
		void updateUBO(size_t id, uint32_t binding, uint32_t frameIndex, const void* data) override;

		void registerTexture(size_t id, uint32_t binding, ShaderStageFlags stages, const std::string& name = "") override;
		void createTexture(size_t id, uint32_t binding, const std::string& texturePath, const createTextureOptions& options = { true }) override;
		void createTextureKTX(size_t id, uint32_t binding, const std::string& texturePath, const createTextureOptions& options = {}) override;

		// ----------------------------------------------------------------
		// Models
		// ----------------------------------------------------------------

		void loadModelObj(size_t id, const std::string& modelPath) override;
		void loadModelglTF(size_t id, const std::string& modelPath, bool genMipmap = false) override;

		// ----------------------------------------------------------------
		// Transforms
		// ----------------------------------------------------------------

		void setModelMatrix(size_t id, const glm::mat4& model) override;
		void setViewMatrix(size_t id, const glm::mat4& view) override;
		void setProjectionMatrix(size_t id, const glm::mat4& proj) override;
		void setMatrices(size_t id, const glm::mat4& model, const glm::mat4& view, const glm::mat4& proj) override;

		glm::mat4 getModelMatrix(size_t id) const override;
		glm::mat4 getViewMatrix(size_t id) const override;
		glm::mat4 getProjectionMatrix(size_t id) const override;

		// ----------------------------------------------------------------
		// Misc
		// ----------------------------------------------------------------

		void setClearColor(float r, float g, float b, float a) override;
		float getAspectRatio() const override;

	private:

	#pragma region Instance
		/**
		 * @brief Creates a Vulkan instance.
		 */
		void createInstance();

		/**
		 * @brief Retrieves the list of required Vulkan extensions for the instance.
		 */
		[[nodiscard]] std::vector<const char*> getRequiredExtensions() const;

		/**
		 * @brief Sets up the Vulkan debug messenger for validation layer messages.
		 */
		void setupDebugMessenger();

		/**
		 * @brief Callback function for Vulkan debug messages.
		 */
		static VKAPI_ATTR vk::Bool32 VKAPI_CALL debugCallback(vk::DebugUtilsMessageSeverityFlagBitsEXT severity, vk::DebugUtilsMessageTypeFlagsEXT type, const vk::DebugUtilsMessengerCallbackDataEXT* pCallbackData, void*);
	#pragma endregion Instance

		/**
		 * @brief Creates a Vulkan surface from an SDL window.
		 * @param window Pointer to the SDL window.
		 */
		void createSurface(SDL_Window* window);

		/**
		 * @brief Finds a supported format from a list of candidates.
		 */
		vk::Format findSupportedFormat(const std::vector<vk::Format>& candidates, vk::ImageTiling tiling, vk::FormatFeatureFlags features);

		/**
		 * @brief Finds a suitable depth format supported by the physical device.
		 * @throws std::runtime_error if no suitable depth format is found.
		 */
		[[nodiscard]] vk::Format findDepthFormat();

		/**
		 * @brief Checks if a depth format includes a stencil component.
		 */
		bool hasStencilComponent(vk::Format format);

		/**
		 * @brief Creates color buffer resources for MSAA.
		 */
		void createColorResources();

		/**
		 * @brief Creates depth buffer resources for depth testing.
		 */
		void createDepthResources();

		/**
		 * @brief Gets render object data by ID.
		 */
		RenderObjectData* getRenderObject(size_t id);
		const RenderObjectData* getRenderObject(size_t id) const;

		/**
		 * @brief Internal implementation for setting vertices (base class contract).
		 */
		void setVerticesImpl(size_t id, const void* vertexData, uint32_t vertexCount, const VertexFormat& format) override;

	private:

		RendererConfig _config;
		uint32_t _semaphoreIndex;
		bool _framebufferResized;

		VulkanContext _ctx;

	#pragma region Instance
		vk::raii::Context _context;

	#ifdef NDEBUG
		const bool _enableValidationLayers = false;
	#else
		const bool _enableValidationLayers = true;
	#endif

		const std::vector<char const*> _validationLayers = { "VK_LAYER_KHRONOS_validation" };
	#pragma endregion Instance

		VulkanDevice _ceDevice;
		VulkanSwapchain _ceSwapChain;
		VulkanPipeline _cePipeline;
		VulkanCommandPool _ceCommandPool;
		VulkanBuffer _ceBuffer;
		VulkanSynchronization _ceSynchronization;

		size_t _nextObjectId = 1;
		std::unordered_map<size_t, RenderObjectData> _renderObjects;
	};
}