#include "renderer/vulkan/ce_vulkan_pipeline.hpp"
#include "ce_vulkan_context.hpp"

namespace ce::renderer
{

	VulkanPipeline::VulkanPipeline()
		: _ctx{}
	{
		CE_LOG_DEBUG("Vulkan pipeline constructor called");
	}

	VulkanPipeline::~VulkanPipeline()
	{
		CE_LOG_DEBUG("Vulkan pipeline destructor called");
	}

	void VulkanPipeline::init(VulkanContext& ctx)
	{
		_ctx = &ctx;
		createDescriptorSetLayout();
	}

	void VulkanPipeline::createDescriptorSetLayout()
	{
		std::vector<vk::DescriptorSetLayoutBinding> bindings;

		vk::DescriptorSetLayoutCreateInfo layoutInfo{};
		layoutInfo.bindingCount = static_cast<uint32_t>(bindings.size());
		layoutInfo.pBindings = bindings.data();

		_ctx->_descriptorSetLayout = vk::raii::DescriptorSetLayout(_ctx->_device, layoutInfo);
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
		multisampling.rasterizationSamples = _ctx->_msaaSamples;
		multisampling.sampleShadingEnable = _ctx->_sampleShadingEnabled ? vk::True : vk::False;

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
			pipelineLayoutInfo.pSetLayouts = &*_ctx->_descriptorSetLayout;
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

		_ctx->_pipelineLayout = vk::raii::PipelineLayout(_ctx->_device, pipelineLayoutInfo);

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
		graphicsPipelineCreateInfo.layout = _ctx->_pipelineLayout;
		graphicsPipelineCreateInfo.renderPass = nullptr;

		vk::PipelineRenderingCreateInfo pipelineRenderingCreateInfo{};
		pipelineRenderingCreateInfo.colorAttachmentCount = 1;
		pipelineRenderingCreateInfo.pColorAttachmentFormats = &_ctx->_swapChainImageFormat;
		pipelineRenderingCreateInfo.depthAttachmentFormat = depthFormat;

		vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> pipelineCreateInfoChain
		{
			graphicsPipelineCreateInfo,
			pipelineRenderingCreateInfo
		};

		_ctx->_graphicsPipeline = vk::raii::Pipeline(_ctx->_device, nullptr, pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>());
	}

	vk::raii::ShaderModule VulkanPipeline::createShaderModule(const std::vector<char>& code) const
	{
		vk::ShaderModuleCreateInfo createInfo{};
		createInfo.codeSize = code.size() * sizeof(char);
		createInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());
		vk::raii::ShaderModule shaderModule{ _ctx->_device, createInfo };

		return shaderModule;
	}

}
