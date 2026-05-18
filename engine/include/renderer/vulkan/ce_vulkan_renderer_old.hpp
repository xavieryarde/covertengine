#pragma once

#include "core/ce_logger.hpp"
#include "core/ce_shared.hpp"
#include "platform/ce_vulkan_window.hpp"
#include "renderer/vulkan/ce_vulkan_context.hpp"
#include "renderer/vulkan/ce_vulkan_instance.hpp"
#include "renderer/vulkan/ce_vulkan_device.hpp"
#include "renderer/vulkan/ce_vulkan_swapchain.hpp"
#include "renderer/vulkan/ce_vulkan_pipeline.hpp"
#include "renderer/vulkan/ce_vulkan_commandpool.hpp"
#include "renderer/vulkan/ce_vulkan_buffer.hpp"
#include "renderer/vulkan/ce_vulkan_synchronization.hpp"
#include <vulkan/vulkan_raii.hpp>
#include <tiny_obj_loader.h>
#include <tiny_gltf.h>
#include <SDL3/SDL.h>
#include <string>
#include <filesystem>
#include <chrono>
#include <thread>
#include <vector>
#include <unordered_map>
#include <memory>

namespace fs = std::filesystem;

namespace ce::renderer
{
	/**
	 * @brief Texture resources stored per binding.
	 */
	struct TextureResources
	{
		VkImage image = VK_NULL_HANDLE;                  ///< Texture image handle
		VmaAllocation allocation = nullptr;              ///< Texture allocation
		vk::raii::ImageView imageView{ nullptr };        ///< Texture image view
		vk::raii::Sampler sampler{ nullptr };            ///< Texture sampler
		uint32_t mipLevels = 1;                          ///< Texture mip levels
		vk::Format format = vk::Format::eUndefined;      ///< Texture format
		std::string path;                                ///< Texture file path (for debugging/reuse)
	};

	/**
	 * @brief Internal render object data stored by the renderer.
	 */
	struct RenderObjectData
	{
		VkBuffer vertexBuffer = VK_NULL_HANDLE;          ///< Vertex buffer handle
		VmaAllocation vertexAllocation = nullptr;        ///< Vertex buffer allocation
		uint32_t vertexCount = 0;                        ///< Number of vertices

		VkBuffer indexBuffer = VK_NULL_HANDLE;           ///< Index buffer handle
		VmaAllocation indexAllocation = nullptr;         ///< Index buffer allocation
		uint32_t indexCount = 0;                         ///< Number of indices

		// Per-binding texture storage (binding index -> TextureResources)
		std::unordered_map<uint32_t, TextureResources> textures;  ///< Textures per binding

		vk::raii::DescriptorPool descriptorPool{ nullptr };      ///< Descriptor pool
		std::vector<vk::raii::DescriptorSet> descriptorSets;     ///< Descriptor sets per frame

		vk::raii::Pipeline pipeline{ nullptr };                  ///< Graphics pipeline
		vk::raii::PipelineLayout pipelineLayout{ nullptr };      ///< Pipeline layout
		vk::raii::DescriptorSetLayout customDescriptorSetLayout{ nullptr }; ///< Custom descriptor set layout (if dynamic UBOs)

		std::string shaderPath;                          ///< Path to shader file (for pipeline recreation)
		std::string vertexShaderPath;                   ///< Path to vertex shader (if separate)
		std::string fragmentShaderPath;                  ///< Path to fragment shader (if separate)
		bool usesSeparateShaders = false;                ///< Whether separate vertex/fragment shaders are used

		MaterialSettings materialSettings;                ///< Material settings
		VertexFormat vertexFormat{};                      ///< Dynamic vertex format descriptor (set via setVertices or setVertexFormat)

		// Per-object UBO matrices 
		glm::mat4 modelMatrix = glm::mat4(1.0f);          ///< Model transformation matrix
		glm::mat4 viewMatrix = glm::mat4(1.0f);           ///< View matrix (camera)
		glm::mat4 projMatrix = glm::mat4(1.0f);           ///< Projection matrix

		// Dynamic UBO support
		std::vector<UBOBinding> uboBindings;              ///< Registered UBO bindings
		std::vector<std::vector<VkBuffer>> dynamicUniformBuffers;  ///< Buffers per binding per frame
		std::vector<std::vector<VmaAllocation>> dynamicUniformAllocations;  ///< Allocations per binding per frame
		std::vector<std::vector<void*>> dynamicUniformBuffersMapped;  ///< Mapped pointers per binding per frame

		// Texture binding support
		std::vector<TextureBinding> textureBindings;      ///< Registered texture bindings

		// Push constants support
		std::vector<uint8_t> pushConstantData;            ///< Current push constant data
		vk::PushConstantRange pushConstantRange;         ///< Range definition (stages, offset, size)
		bool hasPushConstants = false;                    ///< Whether push constants are used
	};

	class VulkanRenderer
	{
	public:

		/**
		 * @brief Default constructor that creates and initializes a VulkanRenderer object.
		 */
		VulkanRenderer();

		/**
		 * @brief Destroys the VulkanRenderer object and cleans up resources.
		 */
		~VulkanRenderer();

		// Delete copy and move constructors and assignment operators to prevent copying or moving
		VulkanRenderer(const VulkanRenderer&) = delete;
		VulkanRenderer& operator=(const VulkanRenderer&) = delete;
		VulkanRenderer(VulkanRenderer&&) = delete;
		VulkanRenderer& operator=(VulkanRenderer&&) = delete;

		/**
		 * @brief Initializes the engine with the specified configuration.
		 * @param config Renderer configuration including MSAA, sample shading, etc.
		 */
		void init(const RendererConfig& config = {});

		/**
		 * @brief Renders a frame with all visible render objects.
		 */
		void drawFrame();

		/**
		 * @brief Processes window events and updates the running state.
		 * @param isRunning Reference to a boolean indicating whether the engine is running.
		 */
		void processEvents(bool& isRunning);

		/**
		 * @brief Clean up, ensuring all operations are complete.
		 */
		void cleanUp();

		/**
		 * @brief Creates a new render object and returns its ID.
		 * @return The unique ID of the created render object.
		 */
		size_t createRenderObject();

		/**
		 * @brief Destroys a render object and frees its resources.
		 * @param id The ID of the render object to destroy.
		 */
		void destroyRenderObject(size_t id);

		/**
		 * @brief Loads a shader for a render object using a combined shader file.
		 * Uses the vertex format set via setVertices() or setVertexFormat().
		 * @param id The render object ID.
		 * @param shaderPath Path to the shader file.
		 * @param settings Material settings for the pipeline.
		 */
		void loadShader(size_t id, const std::string& shaderPath, const MaterialSettings& settings = {});

		/**
		 * @brief Loads separate vertex and fragment shaders for a render object.
		 * Uses the vertex format set via setVertices() or setVertexFormat().
		 * @param id The render object ID.
		 * @param vertexPath Path to the vertex shader file.
		 * @param fragmentPath Path to the fragment shader file.
		 * @param settings Material settings for the pipeline.
		 */
		void loadShader(size_t id, const std::string& vertexPath, const std::string& fragmentPath, const MaterialSettings& settings = {});

		/**
		 * @brief Sets vertex data for a render object (dynamic - works with any vertex type).
		 * Automatically sets the vertex format from the vertex type's getVertexFormat() method.
		 * 
		 * @tparam VertexType Any vertex type that has a static getVertexFormat() method returning VertexFormat.
		 *                    Examples: VertexColor, VertexTextured, VertexPBR, or any custom vertex type.
		 * @param id The render object ID.
		 * @param vertices Vector of vertices of any type with getVertexFormat().
		 * 
		 * @example
		 * // Works with built-in types:
		 * renderer.setVertices(id, std::vector<VertexColor>{...});
		 * renderer.setVertices(id, std::vector<VertexTextured>{...});
		 * 
		 * // Works with custom types:
		 * struct MyCustomVertex {
		 *     glm::vec3 pos;
		 *     glm::vec3 normal;
		 *     glm::vec3 tangent;
		 *     static VertexFormat getVertexFormat() { ... }
		 * };
		 * renderer.setVertices(id, std::vector<MyCustomVertex>{...});
		 */
		template<typename VertexType>
		void setVertices(size_t id, const std::vector<VertexType>& vertices)
		{
			setVerticesImpl(id, vertices.data(), static_cast<uint32_t>(vertices.size()), VertexType::getVertexFormat());
		}

	private:
		/**
		 * @brief Internal implementation for setting vertices.
		 * @param id The render object ID.
		 * @param vertexData Pointer to vertex data.
		 * @param vertexCount Number of vertices.
		 * @param format The vertex format to use.
		 */
		void setVerticesImpl(size_t id, const void* vertexData, uint32_t vertexCount, const VertexFormat& format);

	public:

		/**
		 * @brief Sets a custom vertex format for a render object.
		 * @param id The render object ID.
		 * @param format The vertex format descriptor.
		 */
		void setVertexFormat(size_t id, const VertexFormat& format);

		/**
		 * @brief Sets vertex data from raw memory with the configured vertex format.
		 * @param id The render object ID.
		 * @param vertexData Pointer to vertex data.
		 * @param vertexCount Number of vertices.
		 */
		void setVerticesRaw(size_t id, const void* vertexData, uint32_t vertexCount);

		/**
		 * @brief Sets index data for a render object.
		 * @param id The render object ID.
		 * @param indices Vector of indices.
		 */
		void setIndices(size_t id, const std::vector<uint32_t>& indices);

		/**
		 * @brief Sets the model matrix for a render object.
		 * @param id The render object ID.
		 * @param model The model transformation matrix.
		 */
		void setModelMatrix(size_t id, const glm::mat4& model);

		/**
		 * @brief Sets the view matrix for a render object.
		 * @param id The render object ID.
		 * @param view The view (camera) matrix.
		 */
		void setViewMatrix(size_t id, const glm::mat4& view);

		/**
		 * @brief Sets the projection matrix for a render object.
		 * @param id The render object ID.
		 * @param proj The projection matrix.
		 */
		void setProjectionMatrix(size_t id, const glm::mat4& proj);

		/**
		 * @brief Sets all UBO matrices for a render object at once.
		 * @param id The render object ID.
		 * @param model The model transformation matrix.
		 * @param view The view (camera) matrix.
		 * @param proj The projection matrix.
		 */
		void setMatrices(size_t id, const glm::mat4& model, const glm::mat4& view, const glm::mat4& proj);

		/**
		 * @brief Gets the model matrix for a render object.
		 * @param id The render object ID.
		 * @return The model matrix.
		 */
		glm::mat4 getModelMatrix(size_t id) const;

		/**
		 * @brief Gets the view matrix for a render object.
		 * @param id The render object ID.
		 * @return The view matrix.
		 */
		glm::mat4 getViewMatrix(size_t id) const;

		/**
		 * @brief Gets the projection matrix for a render object.
		 * @param id The render object ID.
		 * @return The projection matrix.
		 */
		glm::mat4 getProjectionMatrix(size_t id) const;

		/**
		 * @brief Gets the current aspect ratio of the swapchain.
		 * @return Width / Height aspect ratio.
		 */
		float getAspectRatio() const;

		/**
		 * @brief Creates a texture for a render object from a file and assigns it to a specific binding.
		 * @param id The render object ID.
		 * @param binding The texture binding index (must match a registered texture binding).
		 * @param texturePath Path to the texture file.
		 * @param options Texture creation options.
		 */
		void createTexture(size_t id, uint32_t binding, const std::string& texturePath, const createTextureOptions& options = { true });

		/**
		 * @brief Creates a texture for a render object from a KTX file and assigns it to a specific binding.
		 * @param id The render object ID.
		 * @param binding The texture binding index (must match a registered texture binding).
		 * @param texturePath Path to the KTX texture file.
		 * @param options Texture creation options.
		 */
		void createTextureKTX(size_t id, uint32_t binding, const std::string& texturePath, const createTextureOptions& options = {});

		/**
		 * @brief Loads a 3D model from an OBJ file for a render object.
		 * @param id The render object ID.
		 * @param modelPath Path to the OBJ model file.
		 */
		void loadModelObj(size_t id, const std::string& modelPath);

		/**
		 * @brief Loads a 3D model from a glTF file for a render object.
		 * @param id The render object ID.
		 * @param modelPath Path to the glTF model file.
		 * @param genMipmap If true, generates mipmaps for textures.
		 */
		void loadModelglTF(size_t id, const std::string& modelPath, bool genMipmap = false);

		/**
		 * @brief Configures push constant range for a render object's pipeline.
		 * Must be called before loadShader() for the push constants to be included.
		 * @param id The render object ID.
		 * @param stages Shader stages that use push constants.
		 * @param offset Offset in bytes (usually 0).
		 * @param size Total size of push constant data in bytes (max 128 bytes typically).
		 */
		void configurePushConstants(size_t id, ShaderStageFlags stages, uint32_t offset, uint32_t size);

		/**
		 * @brief Sets push constant data for a render object.
		 * @param id The render object ID.
		 * @param offset Offset in bytes within push constant range.
		 * @param size Size of data in bytes (must match shader).
		 * @param data Pointer to data to copy.
		 * @note Shader stages are configured via configurePushConstants().
		 */
		void setPushConstants(size_t id, uint32_t offset, uint32_t size, const void* data);

		/**
		 * @brief Registers a UBO binding for dynamic UBO support.
		 * @param id The render object ID.
		 * @param binding Descriptor binding index.
		 * @param size Size of UBO data in bytes.
		 * @param stages Shader stages that use this UBO.
		 * @param name Optional name for debugging.
		 * @param isStatic If true, updateUBO will automatically update all frames in flight (useful for static data like view/projection matrices).
		 */
		void registerUBO(size_t id, uint32_t binding, size_t size, ShaderStageFlags stages, const std::string& name = "", bool isStatic = false);

		/**
		 * @brief Updates a registered UBO with new data.
		 * Uses the current frame index automatically.
		 * @param id The render object ID.
		 * @param binding The UBO binding index.
		 * @param data Pointer to data to copy.
		 */
		void updateUBO(size_t id, uint32_t binding, const void* data);

		/**
		 * @brief Updates a registered UBO with new data for a specific frame.
		 * Overload for when you need to update a frame other than the current one.
		 * @param id The render object ID.
		 * @param binding The UBO binding index.
		 * @param frameIndex The frame index to update.
		 * @param data Pointer to data to copy.
		 */
		void updateUBO(size_t id, uint32_t binding, uint32_t frameIndex, const void* data);

		/**
		 * @brief Registers a texture binding for explicit texture support.
		 * Must be called before loadShader() for the texture binding to be included in the descriptor set layout.
		 * @param id The render object ID.
		 * @param binding Descriptor binding index.
		 * @param stages Shader stages that use this texture.
		 * @param name Optional name for debugging.
		 */
		void registerTexture(size_t id, uint32_t binding, ShaderStageFlags stages, const std::string& name = "");

		/**
		 * @brief Finalizes a render object after all resources are set up.
		 * Must be called after setting vertices, indices, textures, and shaders.
		 * Creates descriptor sets and prepares the object for rendering.
		 * @param id The render object ID.
		 */
		void finalizeRenderObject(size_t id);

		/**
		 * @brief Sets the internal RGBA clear color used for clearing operations.
		 * @param r Red component (typically 0.0 to 1.0).
		 * @param g Green component (typically 0.0 to 1.0).
		 * @param b Blue component (typically 0.0 to 1.0).
		 * @param a Alpha component (typically 0.0 to 1.0).
		 */
		inline void setClearColor(float r, float g, float b, float a)
		{
			_ceCommandPool.setClearColor(r, g, b, a);
		}

		/**
		 * @brief Retrieves the base path for the application.
		 * @return Const pointer to the base path string.
		 */
		inline const char* const getBasePath() const { return _basePath; }

		/**
		 * @brief Retrieves the SDL window.
		 * @return Pointer to the SDL_Window object.
		 */
		inline SDL_Window* getWindow() const { return _ceWindow.getWindow(); }

		/**
		 * @brief Gets the active MSAA sample count.
		 * @return The current MSAA sample count.
		 */
		inline vk::SampleCountFlagBits getMsaaSamples() const { return _ceDevice.getMsaaSamples(); }

		/**
		 * @brief Gets the maximum MSAA sample count supported by hardware.
		 * @return The maximum supported MSAA sample count.
		 */
		inline vk::SampleCountFlagBits getMaxSupportedMsaa() const { return _ceDevice.getMaxSupportedMsaa(); }

		/**
		 * @brief Handles the stop rendering state (e.g., window minimization).
		 * @return True if rendering should continue, false if it should stop.
		 */
		bool handleStopRendering();

		/**
		 * @brief Creates command buffers for rendering.
		 * Must be called after all render objects are finalized and before drawing frames.
		 */
		void createCommandBuffers();

	private:

		/**
		 * @brief Handles the resizing and recreation of the swapchain and dependent resources.
		 */
		void recreateSwapChain();

		/**
		 * @brief Creates a surface.
		 * @param window Pointer to the SDL window.
		 */
		void createSurface(SDL_Window* window);

		/**
		 * @brief Creates color buffer resources for MSAA.
		 */
		void createColorResources();

		/**
		 * @brief Creates depth buffer resources for depth testing.
		 */
		void createDepthResources();

		/**
		 * @brief Finds a suitable depth format supported by the physical device.
		 * @return The first supported depth format.
		 * @throws std::runtime_error if no suitable depth format is found.
		 */
		[[nodiscard]] vk::Format findDepthFormat();

		/**
		 * @brief Finds a supported format from a list of candidates.
		 * @param candidates Vector of format candidates.
		 * @param tiling Required image tiling mode.
		 * @param features Required format feature flags.
		 * @return The first supported format.
		 */
		vk::Format findSupportedFormat(const std::vector<vk::Format>& candidates, vk::ImageTiling tiling, vk::FormatFeatureFlags features);

		/**
		 * @brief Checks if a depth format includes a stencil component.
		 * @param format The format to check.
		 * @return True if the format includes stencil, false otherwise.
		 */
		bool hasStencilComponent(vk::Format format);

		/**
		 * @brief Gets the current frame index for UBO updates.
		 * Use this in your render function to get the correct frame index for updating UBOs.
		 * @return The current frame index (0 to MAX_FRAMES_IN_FLIGHT - 1).
		 */
		inline const uint32_t& getCurrentFrameIndex() { return _ceCommandPool.getCurrentFrame(); }

		/**
		 * @brief Gets render object data by ID.
		 * @param id The render object ID.
		 * @return Pointer to the render object data, or nullptr if not found.
		 */
		RenderObjectData* getRenderObject(size_t id);
		const RenderObjectData* getRenderObject(size_t id) const;

	private:
		const char* _basePath;                                     ///< Base path for application resources
		bool _framebufferResized;                                  ///< Flag indicating if the framebuffer was resized
		bool _stopRendering;                                       ///< Flag to stop rendering (e.g., window minimized)
		uint32_t _semaphoreIndex = 0;                              ///< Current semaphore index for synchronization
		RendererConfig _config;                                    ///< Renderer configuration

		VkImage _colorImage;                                       ///< Vulkan image used for the color buffer
		VmaAllocation _colorAllocation;                            ///< Memory allocation for the color image
		vk::raii::ImageView _colorImageView;                       ///< Vulkan image view for the color image
		VkImage _depthImage;                                       ///< Vulkan image used for the depth buffer
		VmaAllocation _depthAllocation;                            ///< Memory allocation for the depth image
		vk::raii::ImageView _depthImageView;                       ///< Vulkan image view for the depth image

		VulkanWindow _ceWindow;                                    ///< Window manager
		VulkanInstance _ceInstance;                                ///< Vulkan instance
		vk::raii::SurfaceKHR _surface;                             ///< Window surface
		VulkanDevice _ceDevice;                                    ///< Vulkan device manager
		VulkanSwapchain _ceSwapChain;                              ///< Swapchain manager
		VulkanPipeline _cePipeline;                                ///< Pipeline manager (for descriptor set layout)
		VulkanCommandPool _ceCommandPool;                          ///< Command pool and buffer manager
		VulkanBuffer _ceBuffer;                                    ///< Buffer manager
		VulkanSynchronization _ceSynchronization;                  ///< Synchronization primitives manager

		// Multi-object support
		size_t _nextObjectId = 1;                          ///< Next available object ID
		std::unordered_map<size_t, RenderObjectData> _renderObjects; ///< All render objects
	};
}
