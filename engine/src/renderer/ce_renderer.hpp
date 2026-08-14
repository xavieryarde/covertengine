#pragma once

#include "ce/ce_types.hpp"
#include "platform/ce_window.hpp"
#include <glm/glm.hpp>
#include <vector>
#include <string>
#include <memory>
#include <cstddef>
#include <cstdint>

namespace ce::renderer
{
	class Renderer
	{
	public:
		/**
		 * @brief Constructs a renderer bound to a platform window.
		 * @param window Non-owning pointer to the platform window. Must outlive the renderer.
		 */
		explicit Renderer(ce::platform::Window* window) : _window(window) {}

		/**
		 * @brief Virtual destructor for proper cleanup through base pointer.
		 */
		virtual ~Renderer() = default;

		Renderer(const Renderer&) = delete;
		Renderer& operator=(const Renderer&) = delete;
		Renderer(Renderer&&) = delete;
		Renderer& operator=(Renderer&&) = delete;

		// ----------------------------------------------------------------
		// Lifecycle
		// ----------------------------------------------------------------

		/**
		 * @brief Initializes the renderer with the specified configuration.
		 * @param config Renderer configuration including MSAA, sample shading, etc.
		 */
		virtual void init(const RendererConfig& config = {}) = 0;

		/**
		 * @brief Cleans up, ensuring all GPU operations are complete before destruction.
		 */
		virtual void cleanUp() = 0;

		/**
		 * @brief Renders a frame with all visible render objects.
		 */
		virtual void drawFrame() = 0;

		/**
		 * @brief Handles the resizing and recreation of the swapchain/presentation
		 * surface and dependent resources.
		 */
		virtual void recreateSwapChain() = 0;

		/**
		 * @brief Notifies the renderer that the framebuffer has been resized.
		 * The actual recreation is deferred to the next appropriate point in drawFrame().
		 * @param resized True if a resize is pending.
		 */
		virtual void setFramebufferResized(bool resized) = 0;

		/**
		 * @brief Creates command buffers (or the equivalent construct for the backend)
		 * for rendering. Must be called after all render objects are finalized and
		 * before drawing frames.
		 */
		virtual void createCommandBuffers() = 0;

		// ----------------------------------------------------------------
		// Render objects
		// ----------------------------------------------------------------

		/**
		 * @brief Creates a new render object and returns its ID.
		 * @return The unique ID of the created render object.
		 */
		virtual size_t createRenderObject() = 0;

		/**
		 * @brief Destroys a render object and frees its resources.
		 * @param id The ID of the render object to destroy.
		 */
		virtual void destroyRenderObject(size_t id) = 0;

		/**
		 * @brief Finalizes a render object after all resources are set up.
		 * Must be called after setting vertices, indices, textures, and shaders.
		 * @param id The render object ID.
		 */
		virtual void finalizeRenderObject(size_t id) = 0;

		// ----------------------------------------------------------------
		// Shaders
		// ----------------------------------------------------------------

		/**
		 * @brief Loads a shader for a render object using a combined shader file.
		 * Uses the vertex format set via setVertices() or setVertexFormat().
		 * @param id The render object ID.
		 * @param shaderPath Path to the shader file.
		 * @param settings Material settings for the pipeline.
		 */
		virtual void loadShader(size_t id, const std::string& shaderPath, const MaterialSettings& settings = {}) = 0;

		/**
		 * @brief Loads separate vertex and fragment shaders for a render object.
		 * Uses the vertex format set via setVertices() or setVertexFormat().
		 * @param id The render object ID.
		 * @param vertexPath Path to the vertex shader file.
		 * @param fragmentPath Path to the fragment shader file.
		 * @param settings Material settings for the pipeline.
		 */
		virtual void loadShader(size_t id, const std::string& vertexPath, const std::string& fragmentPath, const MaterialSettings& settings = {}) = 0;

		// ----------------------------------------------------------------
		// Vertex / index data
		// ----------------------------------------------------------------

		/**
		 * @brief Sets vertex data for a render object (dynamic - works with any vertex type).
		 * Automatically sets the vertex format from the vertex type's getVertexFormat() method.
		 *
		 * @tparam VertexType Any vertex type that has a static getVertexFormat() method
		 *                    returning VertexFormat.
		 * @param id The render object ID.
		 * @param vertices Vector of vertices of any type with getVertexFormat().
		 *
		 * @note This is a non-virtual template that forwards to the pure virtual
		 * setVerticesImpl() below, since member function templates cannot themselves
		 * be virtual in C++.
		 */
		template<typename VertexType>
		void setVertices(size_t id, const std::vector<VertexType>& vertices)
		{
			setVerticesImpl(id, vertices.data(), static_cast<uint32_t>(vertices.size()), VertexType::getVertexFormat());
		}

		/**
		 * @brief Sets a custom vertex format for a render object.
		 * @param id The render object ID.
		 * @param format The vertex format descriptor.
		 */
		virtual void setVertexFormat(size_t id, const VertexFormat& format) = 0;

		/**
		 * @brief Sets vertex data from raw memory with the configured vertex format.
		 * @param id The render object ID.
		 * @param vertexData Pointer to vertex data.
		 * @param vertexCount Number of vertices.
		 */
		virtual void setVerticesRaw(size_t id, const void* vertexData, uint32_t vertexCount) = 0;

		/**
		 * @brief Sets index data for a render object.
		 * @param id The render object ID.
		 * @param indices Vector of indices.
		 */
		virtual void setIndices(size_t id, const std::vector<uint32_t>& indices) = 0;

		// ----------------------------------------------------------------
		// Push constants / UBOs / textures
		// ----------------------------------------------------------------

		/**
		 * @brief Configures push constant range for a render object's pipeline.
		 * Must be called before loadShader() for the push constants to be included.
		 * @param id The render object ID.
		 * @param stages Shader stages that use push constants.
		 * @param offset Offset in bytes (usually 0).
		 * @param size Total size of push constant data in bytes.
		 */
		virtual void configurePushConstants(size_t id, ShaderStageFlags stages, uint32_t offset, uint32_t size) = 0;

		/**
		 * @brief Sets push constant data for a render object.
		 * @param id The render object ID.
		 * @param offset Offset in bytes within push constant range.
		 * @param size Size of data in bytes (must match shader).
		 * @param data Pointer to data to copy.
		 */
		virtual void setPushConstants(size_t id, uint32_t offset, uint32_t size, const void* data) = 0;

		/**
		 * @brief Registers a UBO binding for dynamic UBO support.
		 * @param id The render object ID.
		 * @param binding Descriptor binding index.
		 * @param size Size of UBO data in bytes.
		 * @param stages Shader stages that use this UBO.
		 * @param name Optional name for debugging.
		 * @param isStatic If true, updateUBO will automatically update all frames in flight.
		 */
		virtual void registerUBO(size_t id, uint32_t binding, size_t size, ShaderStageFlags stages, const std::string& name = "", bool isStatic = false) = 0;

		/**
		 * @brief Updates a registered UBO with new data. Uses the current frame index automatically.
		 * @param id The render object ID.
		 * @param binding The UBO binding index.
		 * @param data Pointer to data to copy.
		 */
		virtual void updateUBO(size_t id, uint32_t binding, const void* data) = 0;

		/**
		 * @brief Updates a registered UBO with new data for a specific frame.
		 * @param id The render object ID.
		 * @param binding The UBO binding index.
		 * @param frameIndex The frame index to update.
		 * @param data Pointer to data to copy.
		 */
		virtual void updateUBO(size_t id, uint32_t binding, uint32_t frameIndex, const void* data) = 0;

		/**
		 * @brief Registers a texture binding for explicit texture support.
		 * Must be called before loadShader() for the texture binding to be included.
		 * @param id The render object ID.
		 * @param binding Descriptor binding index.
		 * @param stages Shader stages that use this texture.
		 * @param name Optional name for debugging.
		 */
		virtual void registerTexture(size_t id, uint32_t binding, ShaderStageFlags stages, const std::string& name = "") = 0;

		/**
		 * @brief Creates a texture for a render object from a file and assigns it to a binding.
		 * @param id The render object ID.
		 * @param binding The texture binding index (must match a registered texture binding).
		 * @param texturePath Path to the texture file.
		 * @param options Texture creation options.
		 */
		virtual void createTexture(size_t id, uint32_t binding, const std::string& texturePath, const createTextureOptions& options = { true }) = 0;

		/**
		 * @brief Creates a texture for a render object from a KTX file and assigns it to a binding.
		 * @param id The render object ID.
		 * @param binding The texture binding index (must match a registered texture binding).
		 * @param texturePath Path to the KTX texture file.
		 * @param options Texture creation options.
		 */
		virtual void createTextureKTX(size_t id, uint32_t binding, const std::string& texturePath, const createTextureOptions& options = {}) = 0;

		// ----------------------------------------------------------------
		// Models
		// ----------------------------------------------------------------

		/**
		 * @brief Loads a 3D model from an OBJ file for a render object.
		 * @param id The render object ID.
		 * @param modelPath Path to the OBJ model file.
		 */
		virtual void loadModelObj(size_t id, const std::string& modelPath) = 0;

		/**
		 * @brief Loads a 3D model from a glTF file for a render object.
		 * @param id The render object ID.
		 * @param modelPath Path to the glTF model file.
		 * @param genMipmap If true, generates mipmaps for textures.
		 */
		virtual void loadModelglTF(size_t id, const std::string& modelPath, bool genMipmap = false) = 0;

		// ----------------------------------------------------------------
		// Transforms
		// ----------------------------------------------------------------

		/**
		 * @brief Sets the model matrix for a render object.
		 */
		virtual void setModelMatrix(size_t id, const glm::mat4& model) = 0;

		/**
		 * @brief Sets the view matrix for a render object.
		 */
		virtual void setViewMatrix(size_t id, const glm::mat4& view) = 0;

		/**
		 * @brief Sets the projection matrix for a render object.
		 */
		virtual void setProjectionMatrix(size_t id, const glm::mat4& proj) = 0;

		/**
		 * @brief Sets all UBO matrices for a render object at once.
		 */
		virtual void setMatrices(size_t id, const glm::mat4& model, const glm::mat4& view, const glm::mat4& proj) = 0;

		/**
		 * @brief Gets the model matrix for a render object.
		 */
		virtual glm::mat4 getModelMatrix(size_t id) const = 0;

		/**
		 * @brief Gets the view matrix for a render object.
		 */
		virtual glm::mat4 getViewMatrix(size_t id) const = 0;

		/**
		 * @brief Gets the projection matrix for a render object.
		 */
		virtual glm::mat4 getProjectionMatrix(size_t id) const = 0;

		// ----------------------------------------------------------------
		// Misc
		// ----------------------------------------------------------------

		/**
		 * @brief Sets the RGBA clear color used for clearing operations.
		 */
		virtual void setClearColor(float r, float g, float b, float a) = 0;

		/**
		 * @brief Gets the current aspect ratio of the swapchain/render target.
		 * @return Width / Height aspect ratio.
		 */
		virtual float getAspectRatio() const = 0;

	protected:
		/**
		 * @brief Internal implementation for setting vertices. Backends implement this;
		 * the public setVertices<T>() template forwards into it.
		 */
		virtual void setVerticesImpl(size_t id, const void* vertexData, uint32_t vertexCount, const VertexFormat& format) = 0;

		ce::platform::Window* _window;
	};

	/**
	 * @brief Factory function for creating an Input instance.
	 * @param window window instance.
	 * @return A unique pointer to the Input instance.
	 */
	[[nodiscard]] std::unique_ptr<Renderer> createRenderer(ce::platform::Window* window);
}