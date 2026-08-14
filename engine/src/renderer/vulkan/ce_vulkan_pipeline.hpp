#pragma once 

#include "ce/ce_logger.hpp"
#include "ce/ce_types.hpp"
#include "ce_vulkan_utils.hpp"
#include <stdexcept>
#include <fstream>
#include <vector>
#include <string>
#include <array>
#include <vulkan/vulkan_raii.hpp>

namespace ce::renderer
{
	class VulkanContext;

	class VulkanPipeline
	{
	public:

		/**
		 * @brief Constructs a VulkanPipeline object.
		 */
		VulkanPipeline();

		/**
		 * @brief Destroys the VulkanPipeline object and cleans up resources.
		 */
		~VulkanPipeline();

		// Delete copy constructor and assignment operator to prevent copying
		VulkanPipeline(const VulkanPipeline&) = delete;
		VulkanPipeline& operator=(const VulkanPipeline&) = delete;

		/**
		 * @brief Initializes the Vulkan pipeline.
		 * @param ctx The Vulkan context.
		 */
		void init(VulkanContext& ctx);

		/**
		 * @brief Creates the graphics pipeline using a combined shader file (vertex and fragment stages).
		 * @param filename The path to the combined shader file (SPIR-V format).
		 * @param depthFormat The format of the depth buffer used for depth testing.
		 * @param vertexFormat The vertex format descriptor to use.
		 * @param settings Material settings for pipeline configuration.
		 * @param pushConstantRange Optional push constant range configuration.
		 * @param customDescriptorSetLayout Optional custom descriptor set layout to use instead of default.
		 */
		void createGraphicsPipeline(const std::string& filename, vk::Format depthFormat, const VertexFormat& vertexFormat, const MaterialSettings& settings = {}, const std::optional<vk::PushConstantRange>& pushConstantRange = std::nullopt, const vk::DescriptorSetLayout* customDescriptorSetLayout = nullptr);

		/**
		 * @brief Creates the graphics pipeline using separate vertex and fragment shader files.
		 * @param vertexShaderPath The path to the vertex shader file (SPIR-V format).
		 * @param fragmentShaderPath The path to the fragment shader file (SPIR-V format).
		 * @param depthFormat The format of the depth buffer used for depth testing.
		 * @param vertexFormat The vertex format descriptor to use.
		 * @param settings Material settings for pipeline configuration.
		 * @param pushConstantRange Optional push constant range configuration.
		 * @param customDescriptorSetLayout Optional custom descriptor set layout to use instead of default.
		 */
		void createGraphicsPipeline(const std::string& vertexShaderPath, const std::string& fragmentShaderPath, vk::Format depthFormat, const VertexFormat& vertexFormat, const MaterialSettings& settings = {}, const std::optional<vk::PushConstantRange>& pushConstantRange = std::nullopt, const vk::DescriptorSetLayout* customDescriptorSetLayout = nullptr);

	private:

		/**
		 * @brief Reads compiled shader bytecode from a file.
		 * @param filename The path to the shader bytecode file.
		 * @return A vector containing the shader bytecode.
		 * @throws std::runtime_error if the file cannot be opened or read.
		 */
		static std::vector<char> readFile(const std::string& filename);

		/**
		 * @brief Creates a Vulkan shader module from the provided bytecode.
		 * @param code The shader bytecode.
		 * @return A Vulkan shader module.
		 */
		[[nodiscard]] vk::raii::ShaderModule createShaderModule(const std::vector<char>& code) const;

		/**
		 * @brief Creates the descriptor set layout defining the structure of descriptor sets.
		 */
		void createDescriptorSetLayout();

		/**
		 * @brief Builds the graphics pipeline with the given shaders and settings.
		 * @param shaderStages Array of shader stage create info.
		 * @param stageCount Number of shader stages.
		 * @param depthFormat The depth buffer format.
		 * @param vertexFormat The vertex format descriptor to use.
		 * @param settings Material settings for pipeline configuration.
		 * @param pushConstantRange Optional push constant range configuration.
		 * @param customDescriptorSetLayout Optional custom descriptor set layout to use instead of default.
		 */
		void buildPipeline(const vk::PipelineShaderStageCreateInfo* shaderStages, uint32_t stageCount, vk::Format depthFormat, const VertexFormat& vertexFormat, const MaterialSettings& settings, const std::optional<vk::PushConstantRange>& pushConstantRange = std::nullopt, const vk::DescriptorSetLayout* customDescriptorSetLayout = nullptr);

	private:
		
		VulkanContext* _ctx;
	};
}