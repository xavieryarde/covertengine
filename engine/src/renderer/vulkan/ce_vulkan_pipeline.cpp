#include "renderer/vulkan/ce_vulkan_pipeline.hpp"
#include <vulkan/vulkan_raii.hpp>

namespace ce::renderer
{
	// Conversion functions from abstracted types to Vulkan types
	namespace
	{
		vk::Format toVkFormat(VertexAttributeFormat format)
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

		vk::VertexInputRate toVkVertexInputRate(VertexInputRate rate)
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

		vk::VertexInputBindingDescription toVkBindingDescription(const VertexBindingDescription& binding)
		{
			return {
				binding.binding,
				binding.stride,
				toVkVertexInputRate(binding.inputRate)
			};
		}

		vk::VertexInputAttributeDescription toVkAttributeDescription(const VertexAttributeDescription& attr)
		{
			return {
				attr.location,
				attr.binding,
				toVkFormat(attr.format),
				attr.offset
			};
		}
	}
	VulkanPipeline::VulkanPipeline()
		: _logicalDevice{ nullptr }
		, _msaaSamples{ nullptr }
		, _swapChainSurfaceFormat{ nullptr }
		, _enableSampleShading{ true }
		, _descriptorSetLayout{ nullptr }
		, _pipelineLayout{ nullptr }
		, _graphicsPipeline{ nullptr }
	{
		CE_LOG_DEBUG("Vulkan pipeline constructor called");
	}

	VulkanPipeline::~VulkanPipeline()
	{
		CE_LOG_DEBUG("Vulkan pipeline destructor called");
	}

	void VulkanPipeline::init(const vk::raii::Device& logicalDevice, const vk::SampleCountFlagBits& msaaSamples, bool enableSampleShading, const vk::SurfaceFormatKHR& swapChainSurfaceFormat)
	{
		_logicalDevice = &logicalDevice;
		_msaaSamples = &msaaSamples;
		_enableSampleShading = enableSampleShading;
		_swapChainSurfaceFormat = &swapChainSurfaceFormat;
		createDescriptorSetLayout();
	}

	void VulkanPipeline::createDescriptorSetLayout()
	{
		std::vector<vk::DescriptorSetLayoutBinding> bindings;

		vk::DescriptorSetLayoutCreateInfo layoutInfo{};
		layoutInfo.bindingCount = static_cast<uint32_t>(bindings.size());
		layoutInfo.pBindings = bindings.data();

		_descriptorSetLayout = vk::raii::DescriptorSetLayout(*_logicalDevice, layoutInfo);
	}

	std::vector<char> VulkanPipeline::readFile(const std::string& filename)
	{
		std::ifstream file(filename, std::ios::ate | std::ios::binary);

		if (!file.is_open())
		{
			throw std::runtime_error("Failed to open file: " + filename);
		}

		size_t fileSize = static_cast<size_t>(file.tellg());
		std::vector<char> buffer(fileSize);

		file.seekg(0);
		file.read(buffer.data(), fileSize);
		file.close();

		return buffer;
	}

	void VulkanPipeline::createGraphicsPipeline(const std::string& filename, vk::Format depthFormat, const VertexFormat& vertexFormat, const MaterialSettings& settings, const std::optional<vk::PushConstantRange>& pushConstantRange, const vk::DescriptorSetLayout* customDescriptorSetLayout)
	{
		CE_LOG_INFO("Creating graphics pipeline from shader file: " << filename);

		vk::raii::ShaderModule shaderModule = createShaderModule(readFile(filename));

		vk::PipelineShaderStageCreateInfo vertShaderStageInfo{};
		vertShaderStageInfo.stage = vk::ShaderStageFlagBits::eVertex;
		vertShaderStageInfo.module = shaderModule;
		vertShaderStageInfo.pName = "vertMain";

		vk::PipelineShaderStageCreateInfo fragShaderStageInfo{};
		fragShaderStageInfo.stage = vk::ShaderStageFlagBits::eFragment;
		fragShaderStageInfo.module = shaderModule;
		fragShaderStageInfo.pName = "fragMain";

		vk::PipelineShaderStageCreateInfo shaderStages[] = { vertShaderStageInfo, fragShaderStageInfo };

		buildPipeline(shaderStages, 2, depthFormat, vertexFormat, settings, pushConstantRange, customDescriptorSetLayout);
	}


	void VulkanPipeline::createGraphicsPipeline(const std::string& vertexShaderPath, const std::string& fragmentShaderPath, vk::Format depthFormat, const VertexFormat& vertexFormat, const MaterialSettings& settings, const std::optional<vk::PushConstantRange>& pushConstantRange, const vk::DescriptorSetLayout* customDescriptorSetLayout)
	{
		CE_LOG_INFO("Creating graphics pipeline from vertex shader: " << vertexShaderPath << " and fragment shader: " << fragmentShaderPath);

		vk::raii::ShaderModule vertShaderModule = createShaderModule(readFile(vertexShaderPath));
		vk::raii::ShaderModule fragShaderModule = createShaderModule(readFile(fragmentShaderPath));

		vk::PipelineShaderStageCreateInfo vertShaderStageInfo{};
		vertShaderStageInfo.stage = vk::ShaderStageFlagBits::eVertex;
		vertShaderStageInfo.module = vertShaderModule;
		vertShaderStageInfo.pName = "vertMain";

		vk::PipelineShaderStageCreateInfo fragShaderStageInfo{};
		fragShaderStageInfo.stage = vk::ShaderStageFlagBits::eFragment;
		fragShaderStageInfo.module = fragShaderModule;
		fragShaderStageInfo.pName = "fragMain";

		vk::PipelineShaderStageCreateInfo shaderStages[] = { vertShaderStageInfo, fragShaderStageInfo };

		buildPipeline(shaderStages, 2, depthFormat, vertexFormat, settings, pushConstantRange, customDescriptorSetLayout);
	}


	void VulkanPipeline::buildPipeline(const vk::PipelineShaderStageCreateInfo* shaderStages, uint32_t stageCount, vk::Format depthFormat, const VertexFormat& vertexFormat, const MaterialSettings& settings, const std::optional<vk::PushConstantRange>& pushConstantRange, const vk::DescriptorSetLayout* customDescriptorSetLayout)
	{
		// Convert abstracted vertex format to Vulkan types
		vk::VertexInputBindingDescription vkBinding = toVkBindingDescription(vertexFormat.bindingDescription);
		std::vector<vk::VertexInputAttributeDescription> vkAttributes;
		vkAttributes.reserve(vertexFormat.attributeDescriptions.size());
		for (const auto& attr : vertexFormat.attributeDescriptions)
		{
			vkAttributes.push_back(toVkAttributeDescription(attr));
		}

		vk::PipelineVertexInputStateCreateInfo vertexInputInfo{};
		vertexInputInfo.vertexBindingDescriptionCount = 1;
		vertexInputInfo.pVertexBindingDescriptions = &vkBinding;
		vertexInputInfo.vertexAttributeDescriptionCount = static_cast<uint32_t>(vkAttributes.size());
		vertexInputInfo.pVertexAttributeDescriptions = vkAttributes.data();

		vk::PipelineInputAssemblyStateCreateInfo inputAssembly{};
		inputAssembly.topology = vk::PrimitiveTopology::eTriangleList;

		vk::PipelineViewportStateCreateInfo viewportState{};
		viewportState.viewportCount = 1;
		viewportState.scissorCount = 1;

		// Rasterization state from MaterialSettings
		vk::PipelineRasterizationStateCreateInfo rasterizer{};
		rasterizer.depthClampEnable = vk::False;
		rasterizer.rasterizerDiscardEnable = vk::False;
		rasterizer.polygonMode = toVkPolygonMode(settings.polygonMode);
		rasterizer.cullMode = toVkCullMode(settings.cullMode);
		rasterizer.frontFace = toVkFrontFace(settings.frontFace);
		rasterizer.depthBiasEnable = vk::False;
		rasterizer.lineWidth = settings.lineWidth;

		// Multisampling
		vk::PipelineMultisampleStateCreateInfo multisampling{};
		multisampling.rasterizationSamples = *_msaaSamples;
		multisampling.sampleShadingEnable = _enableSampleShading ? vk::True : vk::False;

		// Depth stencil from MaterialSettings
		vk::PipelineDepthStencilStateCreateInfo depthStencil{};
		depthStencil.depthTestEnable = settings.depthTestEnable ? vk::True : vk::False;
		depthStencil.depthWriteEnable = settings.depthWriteEnable ? vk::True : vk::False;
		depthStencil.depthCompareOp = toVkCompareOp(settings.depthCompareOp);
		depthStencil.depthBoundsTestEnable = vk::False;
		depthStencil.stencilTestEnable = vk::False;

		// Color blending from MaterialSettings
		vk::PipelineColorBlendAttachmentState colorBlendAttachment{};
		colorBlendAttachment.blendEnable = settings.blendEnable ? vk::True : vk::False;
		colorBlendAttachment.srcColorBlendFactor = toVkBlendFactor(settings.srcColorBlendFactor);
		colorBlendAttachment.dstColorBlendFactor = toVkBlendFactor(settings.dstColorBlendFactor);
		colorBlendAttachment.colorBlendOp = toVkBlendOp(settings.colorBlendOp);
		colorBlendAttachment.srcAlphaBlendFactor = toVkBlendFactor(settings.srcAlphaBlendFactor);
		colorBlendAttachment.dstAlphaBlendFactor = toVkBlendFactor(settings.dstAlphaBlendFactor);
		colorBlendAttachment.alphaBlendOp = toVkBlendOp(settings.alphaBlendOp);
		colorBlendAttachment.colorWriteMask = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA;

		vk::PipelineColorBlendStateCreateInfo colorBlending{};
		colorBlending.logicOpEnable = vk::False;
		colorBlending.logicOp = vk::LogicOp::eCopy;
		colorBlending.attachmentCount = 1;
		colorBlending.pAttachments = &colorBlendAttachment;

		std::vector dynamicStates = {
			vk::DynamicState::eViewport,
			vk::DynamicState::eScissor
		};

		vk::PipelineDynamicStateCreateInfo dynamicState{};
		dynamicState.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size());
		dynamicState.pDynamicStates = dynamicStates.data();

		vk::PipelineLayoutCreateInfo pipelineLayoutInfo{};
		pipelineLayoutInfo.setLayoutCount = 1;
		
		// Use custom descriptor set layout if provided, otherwise use default
		if (customDescriptorSetLayout)
		{
			pipelineLayoutInfo.pSetLayouts = customDescriptorSetLayout;
		}
		else
		{
			pipelineLayoutInfo.pSetLayouts = &*_descriptorSetLayout;
		}
		
		vk::PushConstantRange pcRange;
		if (pushConstantRange.has_value())
		{
			pcRange = pushConstantRange.value();
			pipelineLayoutInfo.pushConstantRangeCount = 1;
			pipelineLayoutInfo.pPushConstantRanges = &pcRange;
		}
		else
		{
			pipelineLayoutInfo.pushConstantRangeCount = 0;
		}

		_pipelineLayout = vk::raii::PipelineLayout(*_logicalDevice, pipelineLayoutInfo);

		vk::GraphicsPipelineCreateInfo graphicsPipelineCreateInfo{};
		graphicsPipelineCreateInfo.stageCount = stageCount;
		graphicsPipelineCreateInfo.pStages = shaderStages;
		graphicsPipelineCreateInfo.pVertexInputState = &vertexInputInfo;
		graphicsPipelineCreateInfo.pInputAssemblyState = &inputAssembly;
		graphicsPipelineCreateInfo.pViewportState = &viewportState;
		graphicsPipelineCreateInfo.pRasterizationState = &rasterizer;
		graphicsPipelineCreateInfo.pMultisampleState = &multisampling;
		graphicsPipelineCreateInfo.pDepthStencilState = &depthStencil;
		graphicsPipelineCreateInfo.pColorBlendState = &colorBlending;
		graphicsPipelineCreateInfo.pDynamicState = &dynamicState;
		graphicsPipelineCreateInfo.layout = _pipelineLayout;
		graphicsPipelineCreateInfo.renderPass = nullptr;

		vk::PipelineRenderingCreateInfo pipelineRenderingCreateInfo{};
		pipelineRenderingCreateInfo.colorAttachmentCount = 1;
		pipelineRenderingCreateInfo.pColorAttachmentFormats = &_swapChainSurfaceFormat->format;
		pipelineRenderingCreateInfo.depthAttachmentFormat = depthFormat;

		vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> pipelineCreateInfoChain
		{
			graphicsPipelineCreateInfo,
			pipelineRenderingCreateInfo
		};

		_graphicsPipeline = vk::raii::Pipeline(*_logicalDevice, nullptr, pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>());
	}

	vk::raii::ShaderModule VulkanPipeline::createShaderModule(const std::vector<char>& code) const
	{
		vk::ShaderModuleCreateInfo createInfo{};
		createInfo.codeSize = code.size() * sizeof(char);
		createInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());
		vk::raii::ShaderModule shaderModule{ *_logicalDevice, createInfo };

		return shaderModule;
	}

	// Conversion helpers
	vk::PolygonMode VulkanPipeline::toVkPolygonMode(PolygonMode mode)
	{
		switch (mode)
		{
			case PolygonMode::Fill:  return vk::PolygonMode::eFill;
			case PolygonMode::Line:  return vk::PolygonMode::eLine;
			case PolygonMode::Point: return vk::PolygonMode::ePoint;
			default: return vk::PolygonMode::eFill;
		}
	}

	vk::CullModeFlags VulkanPipeline::toVkCullMode(CullMode mode)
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

	vk::FrontFace VulkanPipeline::toVkFrontFace(FrontFace face)
	{
		switch (face)
		{
			case FrontFace::CounterClockwise: return vk::FrontFace::eCounterClockwise;
			case FrontFace::Clockwise:        return vk::FrontFace::eClockwise;
			default: return vk::FrontFace::eCounterClockwise;
		}
	}

	vk::CompareOp VulkanPipeline::toVkCompareOp(CompareOp op)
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

	vk::BlendFactor VulkanPipeline::toVkBlendFactor(BlendFactor factor)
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

	vk::BlendOp VulkanPipeline::toVkBlendOp(BlendOp op)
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
}
