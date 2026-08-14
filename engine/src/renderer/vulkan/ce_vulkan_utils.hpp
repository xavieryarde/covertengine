#pragma once
#include "ce_vulkan_context.hpp"
#include <vulkan/vulkan_raii.hpp>
#include <stdio.h>

namespace ce::renderer
{

	/**
	 * @brief Texture resources stored per binding.
	 */
	struct TextureResources
	{
		VulkanAllocator::ImageAllocation image;
		vk::raii::ImageView imageView{ nullptr };
		vk::raii::Sampler sampler{ nullptr };
		uint32_t mipLevels = 1;
		vk::Format format = vk::Format::eUndefined;
		std::string path;
	};

	/**
	 * @brief Internal render object data stored by the renderer.
	 */
	struct RenderObjectData
	{
		VulkanAllocator::BufferAllocation vertexBuffer;
		uint32_t vertexCount = 0;

		VulkanAllocator::BufferAllocation indexBuffer;
		uint32_t indexCount = 0;

		// Per-binding texture storage (binding index -> TextureResources)
		std::unordered_map<uint32_t, TextureResources> textures;

		vk::raii::DescriptorPool descriptorPool{ nullptr };
		std::vector<vk::raii::DescriptorSet> descriptorSets;

		vk::raii::Pipeline pipeline{ nullptr };
		vk::raii::PipelineLayout pipelineLayout{ nullptr };
		vk::raii::DescriptorSetLayout customDescriptorSetLayout{ nullptr };

		std::string shaderPath;
		std::string vertexShaderPath;
		std::string fragmentShaderPath;
		bool usesSeparateShaders = false;

		MaterialSettings materialSettings;
		VertexFormat vertexFormat{};

		glm::mat4 modelMatrix = glm::mat4(1.0f);
		glm::mat4 viewMatrix = glm::mat4(1.0f);
		glm::mat4 projMatrix = glm::mat4(1.0f);

		// Dynamic UBO support
		std::vector<UBOBinding> uboBindings;
		std::vector<std::vector<VulkanAllocator::BufferAllocation>> dynamicUniformBuffers;
		
		// Texture binding support
		std::vector<TextureBinding> textureBindings;

		// Push constants support
		std::vector<uint8_t> pushConstantData;
		vk::PushConstantRange pushConstantRange;
		bool hasPushConstants = false;
	};

	struct DrawObjectData
	{
		VkBuffer vertexBuffer = VK_NULL_HANDLE;
		uint32_t vertexCount = 0;
		VkBuffer indexBuffer = VK_NULL_HANDLE;
		uint32_t indexCount = 0;
		const vk::raii::Pipeline* pipeline = nullptr;
		const vk::raii::PipelineLayout* pipelineLayout = nullptr;
		const vk::raii::DescriptorSet* descriptorSet = nullptr;
		const void* pushConstantData = nullptr;
		uint32_t pushConstantSize = 0;
		vk::ShaderStageFlags pushConstantStages{};
	};

    static inline uint32_t ParseVkVersion(const char* version)
    {
        uint32_t major = 0;
        uint32_t minor = 0;
        uint32_t patch = 0;

        if (version)
        {
            sscanf(version, "%u.%u.%u", &major, &minor, &patch);
        }

        return VK_MAKE_VERSION(major, minor, patch);
    }

    static inline QueueFamilyIndices findQueueFamilies(const vk::raii::PhysicalDevice& device, const vk::raii::SurfaceKHR& surface)
    {
        QueueFamilyIndices indices;

        // Get queue family properties
        std::vector<vk::QueueFamilyProperties> queueFamilies = device.getQueueFamilyProperties();

        // Find queue families that support graphics, compute, present, and (optionally) a dedicated transfer queue
        for (uint32_t i = 0; i < queueFamilies.size(); i++)
        {
            const auto& qf = queueFamilies[i];
            // Check for graphics support
            if ((qf.queueFlags & vk::QueueFlagBits::eGraphics) && !indices._graphicsFamily.has_value())
            {
                indices._graphicsFamily = i;
            }
            // Check for compute support
            if ((qf.queueFlags & vk::QueueFlagBits::eCompute) && !indices._computeFamily.has_value())
            {
                indices._computeFamily = i;
            }
            // Check for present support
            if (!indices._presentFamily.has_value() && device.getSurfaceSupportKHR(i, surface))
            {
                indices._presentFamily = i;
            }
            // Prefer a dedicated transfer queue (transfer bit set, but NOT graphics) if available
            if ((qf.queueFlags & vk::QueueFlagBits::eTransfer) && !(qf.queueFlags & vk::QueueFlagBits::eGraphics))
            {
                if (!indices._transferFamily.has_value())
                {
                    indices._transferFamily = i;
                }
            }
            // If all required queue families are found, we can still continue to try find a dedicated transfer queue
            if (indices.isComplete() && indices._transferFamily.has_value())
            {
                // Found everything including dedicated transfer
                break;
            }
        }

        // Fallback: if no dedicated transfer queue, reuse graphics queue for transfer
        if (!indices._transferFamily.has_value() && indices._graphicsFamily.has_value())
        {
            indices._transferFamily = indices._graphicsFamily;
        }

        return indices;
    }

    static inline SwapChainSupportDetails querySwapChainSupport(const vk::raii::PhysicalDevice& device, const vk::raii::SurfaceKHR& surface)
    {
        SwapChainSupportDetails details;

        // Get surface capabilities
        details.capabilities = device.getSurfaceCapabilitiesKHR(*surface);

        // Get surface formats
        details.formats = device.getSurfaceFormatsKHR(*surface);

        // Get present modes
        details.presentModes = device.getSurfacePresentModesKHR(*surface);

        return details;
    }

	static inline vk::Format toVkFormat(VertexAttributeFormat format)
	{
		switch (format)
		{
			case VertexAttributeFormat::R32Float:
				return vk::Format::eR32Sfloat;
			case VertexAttributeFormat::R32G32Float:
				return vk::Format::eR32G32Sfloat;
			case VertexAttributeFormat::R32G32B32Float:
				return vk::Format::eR32G32B32Sfloat;
			case VertexAttributeFormat::R32G32B32A32Float:
				return vk::Format::eR32G32B32A32Sfloat;
			case VertexAttributeFormat::R32Int:
				return vk::Format::eR32Sint;
			case VertexAttributeFormat::R32G32Int:
				return vk::Format::eR32G32Sint;
			case VertexAttributeFormat::R32G32B32Int:
				return vk::Format::eR32G32B32Sint;
			case VertexAttributeFormat::R32G32B32A32Int:
				return vk::Format::eR32G32B32A32Sint;
			case VertexAttributeFormat::R32UInt:
				return vk::Format::eR32Uint;
			case VertexAttributeFormat::R32G32UInt:
				return vk::Format::eR32G32Uint;
			case VertexAttributeFormat::R32G32B32UInt:
				return vk::Format::eR32G32B32Uint;
			case VertexAttributeFormat::R32G32B32A32UInt:
				return vk::Format::eR32G32B32A32Uint;
			default:
				return vk::Format::eR32Sfloat;
		}
	}

	static inline vk::VertexInputRate toVkVertexInputRate(VertexInputRate rate)
	{
		switch (rate)
		{
			case VertexInputRate::PerVertex:
				return vk::VertexInputRate::eVertex;
			case VertexInputRate::PerInstance:
				return vk::VertexInputRate::eInstance;
			default:
				return vk::VertexInputRate::eVertex;
		}
	}

	static inline vk::VertexInputBindingDescription toVkBindingDescription(const VertexBindingDescription& binding)
	{
		return {
			binding.binding,
			binding.stride,
			toVkVertexInputRate(binding.inputRate)
		};
	}

	static inline vk::VertexInputAttributeDescription toVkAttributeDescription(const VertexAttributeDescription& attr)
	{
		return {
			attr.location,
			attr.binding,
			toVkFormat(attr.format),
			attr.offset
		};
	}

	static inline vk::PolygonMode toVkPolygonMode(PolygonMode mode)
	{
		switch (mode)
		{
			case PolygonMode::Fill:  return vk::PolygonMode::eFill;
			case PolygonMode::Line:  return vk::PolygonMode::eLine;
			case PolygonMode::Point: return vk::PolygonMode::ePoint;
			default: return vk::PolygonMode::eFill;
		}
	}

	static inline vk::CullModeFlags toVkCullMode(CullMode mode)
	{
		switch (mode)
		{
			case CullMode::None:         return vk::CullModeFlagBits::eNone;
			case CullMode::Front:        return vk::CullModeFlagBits::eFront;
			case CullMode::Back:         return vk::CullModeFlagBits::eBack;
			case CullMode::FrontAndBack: return vk::CullModeFlagBits::eFrontAndBack;
			default: return vk::CullModeFlagBits::eBack;
		}
	}

	static inline vk::FrontFace toVkFrontFace(FrontFace face)
	{
		switch (face)
		{
			case FrontFace::CounterClockwise: return vk::FrontFace::eCounterClockwise;
			case FrontFace::Clockwise:        return vk::FrontFace::eClockwise;
			default: return vk::FrontFace::eCounterClockwise;
		}
	}

	static inline vk::CompareOp toVkCompareOp(CompareOp op)
	{
		switch (op)
		{
			case CompareOp::Never:          return vk::CompareOp::eNever;
			case CompareOp::Less:           return vk::CompareOp::eLess;
			case CompareOp::Equal:          return vk::CompareOp::eEqual;
			case CompareOp::LessOrEqual:    return vk::CompareOp::eLessOrEqual;
			case CompareOp::Greater:        return vk::CompareOp::eGreater;
			case CompareOp::NotEqual:       return vk::CompareOp::eNotEqual;
			case CompareOp::GreaterOrEqual: return vk::CompareOp::eGreaterOrEqual;
			case CompareOp::Always:         return vk::CompareOp::eAlways;
			default: return vk::CompareOp::eLess;
		}
	}

	static inline vk::BlendFactor toVkBlendFactor(BlendFactor factor)
	{
		switch (factor)
		{
			case BlendFactor::Zero:             return vk::BlendFactor::eZero;
			case BlendFactor::One:              return vk::BlendFactor::eOne;
			case BlendFactor::SrcColor:         return vk::BlendFactor::eSrcColor;
			case BlendFactor::OneMinusSrcColor: return vk::BlendFactor::eOneMinusSrcColor;
			case BlendFactor::DstColor:         return vk::BlendFactor::eDstColor;
			case BlendFactor::OneMinusDstColor: return vk::BlendFactor::eOneMinusDstColor;
			case BlendFactor::SrcAlpha:         return vk::BlendFactor::eSrcAlpha;
			case BlendFactor::OneMinusSrcAlpha: return vk::BlendFactor::eOneMinusSrcAlpha;
			case BlendFactor::DstAlpha:         return vk::BlendFactor::eDstAlpha;
			case BlendFactor::OneMinusDstAlpha: return vk::BlendFactor::eOneMinusDstAlpha;
			default: return vk::BlendFactor::eOne;
		}
	}

	static inline vk::BlendOp toVkBlendOp(BlendOp op)
	{
		switch (op)
		{
			case BlendOp::Add:             return vk::BlendOp::eAdd;
			case BlendOp::Subtract:        return vk::BlendOp::eSubtract;
			case BlendOp::ReverseSubtract: return vk::BlendOp::eReverseSubtract;
			case BlendOp::Min:             return vk::BlendOp::eMin;
			case BlendOp::Max:             return vk::BlendOp::eMax;
			default: return vk::BlendOp::eAdd;
		}
	}

	static inline vk::ShaderStageFlags toVkShaderStageFlags(ShaderStageFlags stages)
	{
		vk::ShaderStageFlags flags{};
		if ((stages & ShaderStageFlags::Vertex) != ShaderStageFlags::None)
			flags |= vk::ShaderStageFlagBits::eVertex;
		if ((stages & ShaderStageFlags::TessellationControl) != ShaderStageFlags::None)
			flags |= vk::ShaderStageFlagBits::eTessellationControl;
		if ((stages & ShaderStageFlags::TessellationEvaluation) != ShaderStageFlags::None)
			flags |= vk::ShaderStageFlagBits::eTessellationEvaluation;
		if ((stages & ShaderStageFlags::Geometry) != ShaderStageFlags::None)
			flags |= vk::ShaderStageFlagBits::eGeometry;
		if ((stages & ShaderStageFlags::Fragment) != ShaderStageFlags::None)
			flags |= vk::ShaderStageFlagBits::eFragment;
		if ((stages & ShaderStageFlags::Compute) != ShaderStageFlags::None)
			flags |= vk::ShaderStageFlagBits::eCompute;
		return flags;
	}

}