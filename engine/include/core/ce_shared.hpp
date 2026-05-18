#pragma once

#include <string>
#include <functional>
#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/hash.hpp>
#include <vector>
#include <optional>
#include <array>
#include <cstdint>

// Forward declarations - Vulkan types only used internally
namespace vk {
	enum class Format : int32_t;
	enum class VertexInputRate : int32_t;
	struct VertexInputBindingDescription;
	struct VertexInputAttributeDescription;
}

namespace ce
{

	// Constants
	inline constexpr int WINDOW_WIDTH = 800;                           ///< Default window width
	inline constexpr int WINDOW_HEIGHT = 600;                          ///< Default window height
	inline constexpr int MAX_FRAMES_IN_FLIGHT = 2;                     ///< Maximum frames being processed simultaneously
	inline constexpr const char* APP_NAME = "A Broken World";          ///< Application name
	inline constexpr const char* ENGINE_NAME = "Covert Engine";        ///< Engine name
	inline constexpr const char* SDL_APP_VERSION = "1.0.0";            ///< Application version string
	inline constexpr const char* APP_IDENTIFIER = "com.lostsignal.abrokenworld";  ///< Unique application identifier
	inline constexpr uint32_t ENGINE_VERSION = ((((uint32_t)(1)) << 22U) | (((uint32_t)(0)) << 12U) | ((uint32_t)(0)));  ///< Engine version (VK_MAKE_VERSION equivalent)
	inline constexpr uint32_t APP_VERSION = ((((uint32_t)(1)) << 22U) | (((uint32_t)(0)) << 12U) | ((uint32_t)(0)));     ///< Application version (VK_MAKE_VERSION equivalent)
	inline constexpr uint32_t VULKAN_API_VERSION = ((((uint32_t)(1)) << 22U) | (((uint32_t)(3)) << 12U) | ((uint32_t)(0)));  ///< Target Vulkan API version 1.3.0

	/**
	 * @brief Vertex input rate - how vertex data is read.
	 */
	enum class VertexInputRate
	{
		PerVertex,   ///< Data is per-vertex
		PerInstance  ///< Data is per-instance (for instanced rendering)
	};

	/**
	 * @brief Vertex attribute format - the data type and size of each attribute.
	 */
	enum class VertexAttributeFormat
	{
		// Float formats
		R32Float,      ///< Single float
		R32G32Float,   ///< vec2 (2 floats)
		R32G32B32Float,///< vec3 (3 floats)
		R32G32B32A32Float, ///< vec4 (4 floats)
		
		// Integer formats
		R32Int,        ///< Single int32
		R32G32Int,     ///< ivec2 (2 int32s)
		R32G32B32Int,  ///< ivec3 (3 int32s)
		R32G32B32A32Int, ///< ivec4 (4 int32s)
		
		// Unsigned integer formats
		R32UInt,       ///< Single uint32
		R32G32UInt,    ///< uvec2 (2 uint32s)
		R32G32B32UInt, ///< uvec3 (3 uint32s)
		R32G32B32A32UInt, ///< uvec4 (4 uint32s)
	};

	/**
	 * @brief Shader stage flags - which shader stages use a resource.
	 * Can be combined using bitwise OR (|).
	 */
	enum class ShaderStageFlags : uint32_t
	{
		None = 0,
		Vertex = 1 << 0,      ///< Vertex shader stage
		TessellationControl = 1 << 1,  ///< Tessellation control shader stage
		TessellationEvaluation = 1 << 2, ///< Tessellation evaluation shader stage
		Geometry = 1 << 3,    ///< Geometry shader stage
		Fragment = 1 << 4,    ///< Fragment shader stage
		Compute = 1 << 5,     ///< Compute shader stage
		AllGraphics = Vertex | TessellationControl | TessellationEvaluation | Geometry | Fragment,  ///< All graphics stages
		All = 0x7FFFFFFF     ///< All stages
	};

	// Bitwise operators for ShaderStageFlags
	inline ShaderStageFlags operator|(ShaderStageFlags a, ShaderStageFlags b)
	{
		return static_cast<ShaderStageFlags>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
	}

	inline ShaderStageFlags operator&(ShaderStageFlags a, ShaderStageFlags b)
	{
		return static_cast<ShaderStageFlags>(static_cast<uint32_t>(a) & static_cast<uint32_t>(b));
	}

	inline ShaderStageFlags& operator|=(ShaderStageFlags& a, ShaderStageFlags b)
	{
		a = a | b;
		return a;
	}

	/**
	 * @brief Vertex binding description - describes how vertex data is organized.
	 */
	struct VertexBindingDescription
	{
		uint32_t binding = 0;              ///< Binding index
		uint32_t stride = 0;                ///< Byte stride between consecutive elements
		VertexInputRate inputRate = VertexInputRate::PerVertex;  ///< Input rate
	};

	/**
	 * @brief Vertex attribute description - describes a single vertex attribute.
	 */
	struct VertexAttributeDescription
	{
		uint32_t location = 0;             ///< Shader location (layout location)
		uint32_t binding = 0;              ///< Binding index (matches VertexBindingDescription)
		VertexAttributeFormat format = VertexAttributeFormat::R32Float;  ///< Data format
		uint32_t offset = 0;               ///< Byte offset from start of vertex
	};

	/**
	 * @brief MSAA sample count options.
	 * The renderer will automatically fall back to the highest supported count if requested is unavailable.
	 */
	enum class MsaaSamples
	{
		None = 1,   ///< No multisampling
		X2 = 2,     ///< 2x MSAA
		X4 = 4,     ///< 4x MSAA
		X8 = 8,     ///< 8x MSAA
		X16 = 16,   ///< 16x MSAA
		X32 = 32,   ///< 32x MSAA
		X64 = 64,   ///< 64x MSAA
		Max = 0     ///< Use maximum supported by hardware
	};

	/**
	 * @brief Polygon fill mode for rasterization.
	 */
	enum class PolygonMode
	{
		Fill,       ///< Fill polygons (default)
		Line,       ///< Draw wireframe
		Point       ///< Draw vertices as points
	};

	/**
	 * @brief Face culling mode.
	 */
	enum class CullMode
	{
		None,       ///< No culling (draw both faces)
		Front,      ///< Cull front faces
		Back,       ///< Cull back faces (default)
		FrontAndBack ///< Cull both faces
	};

	/**
	 * @brief Front face winding order.
	 */
	enum class FrontFace
	{
		CounterClockwise,  ///< Counter-clockwise vertices are front (default)
		Clockwise          ///< Clockwise vertices are front
	};

	/**
	 * @brief Depth comparison function.
	 */
	enum class CompareOp
	{
		Never,          ///< Never pass
		Less,           ///< Pass if source < destination (default)
		Equal,          ///< Pass if source == destination
		LessOrEqual,    ///< Pass if source <= destination
		Greater,        ///< Pass if source > destination
		NotEqual,       ///< Pass if source != destination
		GreaterOrEqual, ///< Pass if source >= destination
		Always          ///< Always pass
	};

	/**
	 * @brief Blend factor for color blending.
	 */
	enum class BlendFactor
	{
		Zero,
		One,
		SrcColor,
		OneMinusSrcColor,
		DstColor,
		OneMinusDstColor,
		SrcAlpha,
		OneMinusSrcAlpha,
		DstAlpha,
		OneMinusDstAlpha
	};

	/**
	 * @brief Blend operation.
	 */
	enum class BlendOp
	{
		Add,
		Subtract,
		ReverseSubtract,
		Min,
		Max
	};

	/**
	 * @brief Global renderer configuration.
	 * Set these before calling init() to configure the renderer behavior.
	 */
	struct RendererConfig
	{
		MsaaSamples msaaSamples = MsaaSamples::Max;  ///< Desired MSAA level (auto-fallback if unsupported)
		bool enableSampleShading = true;            ///< Enable sample shading for better quality
		bool vsync = true;                          ///< Enable vertical sync
	};

	/**
	 * @brief Material settings that control pipeline state for a render object.
	 * Each material can have different culling, depth testing, blending, etc.
	 */
	struct MaterialSettings
	{
		// Rasterization
		PolygonMode polygonMode = PolygonMode::Fill;  ///< Polygon fill mode
		CullMode cullMode = CullMode::Back;           ///< Face culling mode
		FrontFace frontFace = FrontFace::CounterClockwise; ///< Front face winding
		float lineWidth = 1.0f;                       ///< Line width for wireframe mode

		// Depth testing
		bool depthTestEnable = true;                  ///< Enable depth testing
		bool depthWriteEnable = true;                 ///< Enable depth writes
		CompareOp depthCompareOp = CompareOp::Less;   ///< Depth comparison operation

		// Blending
		bool blendEnable = false;                     ///< Enable alpha blending
		BlendFactor srcColorBlendFactor = BlendFactor::SrcAlpha;
		BlendFactor dstColorBlendFactor = BlendFactor::OneMinusSrcAlpha;
		BlendOp colorBlendOp = BlendOp::Add;
		BlendFactor srcAlphaBlendFactor = BlendFactor::One;
		BlendFactor dstAlphaBlendFactor = BlendFactor::Zero;
		BlendOp alphaBlendOp = BlendOp::Add;
	};

	/**
	 * @brief Window configuration parameters.
	 */
	struct WindowInfo
	{
		std::string_view title = APP_NAME;       ///< Window title
		int width = WINDOW_WIDTH;                ///< Window width
		int height = WINDOW_HEIGHT;              ///< Window height
		//bool isFullscreen;                     ///< Fullscreen state (commented out)
	};

	/**
	 * @brief Application metadata.
	 */
	struct AppInfo
	{
		std::string_view name = APP_NAME;        ///< Application name
		std::string_view version = SDL_APP_VERSION;  ///< Application version
		std::string_view identifier = APP_IDENTIFIER;  ///< Unique identifier
	};

	/**
	 * @brief Engine configuration and metadata.
	 */
	struct EngineInfo
	{
		std::string_view appName = APP_NAME;     ///< Application name
		std::string_view engineName = ENGINE_NAME;  ///< Engine name
		uint32_t appVersion = APP_VERSION;       ///< Application version
		uint32_t engineVersion = ENGINE_VERSION; ///< Engine version
		uint32_t apiVersion = VULKAN_API_VERSION;  ///< Vulkan API version
	};

	/**
	 * @brief Dynamic vertex format descriptor.
	 * Replaces VertexType enum for flexible vertex format support.
	 * Uses abstracted types - no Vulkan dependencies in public API.
	 * 
	 * @note When creating custom vertex types, you may also want to implement:
	 * - `operator==` for equality comparison (needed for hash containers)
	 * - `std::hash` specialization (needed for hash containers like std::unordered_map)
	 * These are optional unless you plan to use your vertex type as a key in hash-based containers.
	 */
	struct VertexFormat
	{
		VertexBindingDescription bindingDescription;
		std::vector<VertexAttributeDescription> attributeDescriptions;
		size_t vertexSize = 0;  ///< Size of a single vertex in bytes
		bool supportsTextures = false;  ///< Whether this format supports texture coordinates (for descriptor set layout)

		/**
		 * @brief Creates a vertex format from binding and attribute descriptions.
		 */
		static VertexFormat create(
			const VertexBindingDescription& binding,
			const std::vector<VertexAttributeDescription>& attributes,
			size_t vertexSizeBytes,
			bool supportsTextures = false)
		{
			VertexFormat format;
			format.bindingDescription = binding;
			format.attributeDescriptions = attributes;
			format.vertexSize = vertexSizeBytes;
			format.supportsTextures = supportsTextures;
			return format;
		}
	};


	/**
	 * @brief Base vertex for colored meshes (no texture).
	 */
	struct VertexColor
	{
		glm::vec3 pos;    ///< 3D position
		glm::vec3 color;  ///< RGB color

		static VertexFormat getVertexFormat()
		{
			VertexBindingDescription binding;
			binding.binding = 0;
			binding.stride = sizeof(VertexColor);
			binding.inputRate = VertexInputRate::PerVertex;

			std::vector<VertexAttributeDescription> attributes;
			attributes.push_back({0, 0, VertexAttributeFormat::R32G32B32Float, static_cast<uint32_t>(offsetof(VertexColor, pos))});
			attributes.push_back({1, 0, VertexAttributeFormat::R32G32B32Float, static_cast<uint32_t>(offsetof(VertexColor, color))});

			return VertexFormat::create(binding, attributes, sizeof(VertexColor), false);
		}

		bool operator==(const VertexColor& other) const
		{
			return pos == other.pos && color == other.color;
		}
	};

	/**
	 * @brief Vertex for textured meshes.
	 */
	struct VertexTextured
	{
		glm::vec3 pos;       ///< 3D position
		glm::vec3 color;     ///< RGB color (can be used for tinting)
		glm::vec2 texCoord;  ///< Texture coordinates

		static VertexFormat getVertexFormat()
		{
			VertexBindingDescription binding;
			binding.binding = 0;
			binding.stride = sizeof(VertexTextured);
			binding.inputRate = VertexInputRate::PerVertex;

			std::vector<VertexAttributeDescription> attributes;
			attributes.push_back({0, 0, VertexAttributeFormat::R32G32B32Float, static_cast<uint32_t>(offsetof(VertexTextured, pos))});
			attributes.push_back({1, 0, VertexAttributeFormat::R32G32B32Float, static_cast<uint32_t>(offsetof(VertexTextured, color))});
			attributes.push_back({2, 0, VertexAttributeFormat::R32G32Float, static_cast<uint32_t>(offsetof(VertexTextured, texCoord))});

			return VertexFormat::create(binding, attributes, sizeof(VertexTextured), true);
		}

		bool operator==(const VertexTextured& other) const
		{
			return pos == other.pos && color == other.color && texCoord == other.texCoord;
		}
	};

	/**
	 * @brief Vertex for PBR rendering (position, normal, texcoord).
	 */
	struct VertexPBR
	{
		glm::vec3 pos;       ///< 3D position
		glm::vec3 normal;    ///< Surface normal
		glm::vec2 texCoord;  ///< Texture coordinates

		static VertexFormat getVertexFormat()
		{
			VertexBindingDescription binding;
			binding.binding = 0;
			binding.stride = sizeof(VertexPBR);
			binding.inputRate = VertexInputRate::PerVertex;

			std::vector<VertexAttributeDescription> attributes;
			attributes.push_back({0, 0, VertexAttributeFormat::R32G32B32Float, static_cast<uint32_t>(offsetof(VertexPBR, pos))});
			attributes.push_back({1, 0, VertexAttributeFormat::R32G32B32Float, static_cast<uint32_t>(offsetof(VertexPBR, normal))});
			attributes.push_back({2, 0, VertexAttributeFormat::R32G32Float, static_cast<uint32_t>(offsetof(VertexPBR, texCoord))});

			return VertexFormat::create(binding, attributes, sizeof(VertexPBR), true);
		}

		bool operator==(const VertexPBR& other) const
		{
			return pos == other.pos && normal == other.normal && texCoord == other.texCoord;
		}
	};

	// Alias for convenience
	using Vertex = VertexTextured;

	/**
	 * @brief Uniform buffer object for shader transformations.
	 */
	struct UniformBufferObject
	{
		alignas(16) glm::mat4 model;  ///< Model transformation matrix
		alignas(16) glm::mat4 view;   ///< View transformation matrix
		alignas(16) glm::mat4 proj;   ///< Projection transformation matrix
	};

	/**
	 * @brief UBO binding information for dynamic UBO registration.
	 */
	struct UBOBinding
	{
		uint32_t binding;                    ///< Descriptor binding index
		size_t size;                         ///< Size of UBO data in bytes
		ShaderStageFlags stages;             ///< Which shader stages use it
		std::string name;                    ///< Optional name for debugging
		bool isStatic = false;               ///< If true, updateUBO will update all frames in flight automatically
	};

	/**
	 * @brief Texture binding information for explicit texture registration.
	 */
	struct TextureBinding
	{
		uint32_t binding;                    ///< Descriptor binding index
		ShaderStageFlags stages;             ///< Which shader stages use it
		std::string name;                    ///< Optional name for debugging
	};

	/**
	 * @brief Texture filtering options
	 */
	enum class Filter
	{
		NEAREST, ///< Nearest-neighbor filtering (pixelated look)
		LINEAR   ///< Linear interpolation filtering (smooth look)
	};

	/**
	 * @brief Texture wrapping modes defining how UVs outside [0,1] are handled.
	 */
	enum class WrapMode
	{
		REPEAT,          ///< Repeats the texture indefinitely
		MIRRORED_REPEAT, ///< Repeats the texture but mirrors every other repetition
		CLAMP_TO_EDGE,   ///< Clamps UVs to the last texel edge
		CLAMP_TO_BORDER  ///< Uses a border color for UVs outside range
	};

	/**
	 * @brief Texture creation configuration options.
	 */
	struct createTextureOptions
	{
		bool genMipmap = false;                   ///< If true, automatically generate mipmaps
		Filter filter = Filter::LINEAR;           ///< Magnification and minification filter mode
		Filter mipmapFilter = Filter::LINEAR;     ///< Mipmap level interpolation filter
		WrapMode wrap = WrapMode::REPEAT;         ///< Texture coordinate wrapping mode
	};

}

namespace std
{
	template <>
	struct hash<ce::VertexColor>
	{
		size_t operator()(ce::VertexColor const& vertex) const noexcept
		{
			size_t h1 = hash<glm::vec3>()(vertex.pos);
			size_t h2 = hash<glm::vec3>()(vertex.color);
			return ((h1 ^ (h2 << 1)) >> 1);
		}
	};

	template <>
	struct hash<ce::VertexTextured>
	{
		size_t operator()(ce::VertexTextured const& vertex) const noexcept
		{
			size_t h1 = hash<glm::vec3>()(vertex.pos);
			size_t h2 = hash<glm::vec3>()(vertex.color);
			size_t h3 = hash<glm::vec2>()(vertex.texCoord);
			return ((h1 ^ (h2 << 1)) >> 1) ^ (h3 << 1);
		}
	};

	template <>
	struct hash<ce::VertexPBR>
	{
		size_t operator()(ce::VertexPBR const& vertex) const noexcept
		{
			size_t h1 = hash<glm::vec3>()(vertex.pos);
			size_t h2 = hash<glm::vec3>()(vertex.normal);
			size_t h3 = hash<glm::vec2>()(vertex.texCoord);
			return ((h1 ^ (h2 << 1)) >> 1) ^ (h3 << 1);
		}
	};
}
