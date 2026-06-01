#pragma once

#include "ce/ce_logger.hpp"
#include "SDL3/SDL_vulkan.h"
#include <vulkan/vulkan_raii.hpp>
#include <vector>
#include <string>

namespace ce::platform
{
	class Window;
}

namespace ce::renderer
{
	class VulkanContext; 

	class VulkanRenderer
	{
	public:

		/**
		 * @brief Default constructor.
		 */
		VulkanRenderer(ce::platform::Window* window);

		/**
		 * @brief Destructor to cleans up resources.
		 */
		~VulkanRenderer();

	private:

	#pragma region Instance
		/**
		 * @brief Creates an instance
		 * @param appName The name of the application.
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
		 * @param severity The severity of the debug message.
		 * @param type The type of the debug message.
		 * @param pCallbackData Pointer to the callback data containing message details.
		 * @param userData User-defined data passed to the callback (not used here).
		 * @return A boolean indicating whether the Vulkan call that triggered the callback should be aborted.
		 */
		static VKAPI_ATTR vk::Bool32 VKAPI_CALL debugCallback(vk::DebugUtilsMessageSeverityFlagBitsEXT severity, vk::DebugUtilsMessageTypeFlagsEXT type, const vk::DebugUtilsMessengerCallbackDataEXT* pCallbackData, void*);
	#pragma endregion Instance

		/**
		 * @brief Creates a surface.
		 * @param window Pointer to the SDL window.
		 */
		void createSurface(SDL_Window* window);

	private:

		ce::platform::Window* _window;
		VulkanContext _ctx;

	#pragma region Instance
		vk::raii::Context _context;
		vk::raii::Instance _instance;
		vk::raii::DebugUtilsMessengerEXT _debugMessenger;

	#ifdef NDEBUG
		const bool _enableValidationLayers = false;
	#else
		const bool _enableValidationLayers = true;
	#endif

		const std::vector<char const*> _validationLayers = { "VK_LAYER_KHRONOS_validation" };
	#pragma endregion Instance

		vk::raii::SurfaceKHR _surface;
	};
}