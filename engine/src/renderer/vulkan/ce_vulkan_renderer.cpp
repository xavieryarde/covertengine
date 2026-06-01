#include "renderer/vulkan/ce_vulkan_renderer.hpp"
#include "renderer/vulkan/ce_vulkan_context.hpp"
#include "platform/ce_window.hpp"

namespace ce::renderer
{
	VulkanRenderer::VulkanRenderer(ce::platform::Window* window)
        : _window{ window }
        , _context{}
        , _instance{ nullptr }
        , _debugMessenger{ nullptr }
        , _surface{ nullptr }
    {
        _ctx._window = _window;
    }

    VulkanRenderer::~VulkanRenderer()
    {

    }

#pragma region Instance
    void VulkanRenderer::createInstance()
    {

        vk::ApplicationInfo appInfo{};
        appInfo.pApplicationName = _window->getAppName();
        appInfo.applicationVersion = ParseVkVersion(_window->getAppVersion());
        appInfo.pEngineName = "Covert Engine";
        appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
        appInfo.apiVersion = VK_API_VERSION_1_3;

        // Get the required layers
        std::vector<char const*> requiredLayers;
        if (_enableValidationLayers)
        {
            requiredLayers.assign(_validationLayers.begin(), _validationLayers.end());
        }

        // Check if the required layers are supported by the Vulkan implementation.
        auto layerProperties = _context.enumerateInstanceLayerProperties();
        for (auto const& requiredLayer : requiredLayers)
        {
            if (std::ranges::none_of(layerProperties,
                [requiredLayer](auto const& layerProperty)
                {
                    return strcmp(layerProperty.layerName, requiredLayer) == 0;
                }))
            {
                throw std::runtime_error("Required layer not supported: " + std::string(requiredLayer));
            }
        }

        // Get the required extensions.
        auto requiredExtensions = getRequiredExtensions();

        // Check if the required extensions are supported by the Vulkan implementation.
        auto extensionProperties = _context.enumerateInstanceExtensionProperties();
        for (auto const& requiredExtension : requiredExtensions)
        {
            if (std::ranges::none_of(extensionProperties,
                [requiredExtension](auto const& extensionProperty)
                {
                    return strcmp(extensionProperty.extensionName, requiredExtension) == 0;
                }))
            {
                throw std::runtime_error("Required extension not supported: " + std::string(requiredExtension));
            }
        }

        vk::InstanceCreateInfo createInfo{};
        createInfo.pApplicationInfo = &appInfo;
        createInfo.enabledLayerCount = static_cast<uint32_t>(requiredLayers.size());
        createInfo.ppEnabledLayerNames = requiredLayers.data();
        createInfo.enabledExtensionCount = static_cast<uint32_t>(requiredExtensions.size());
        createInfo.ppEnabledExtensionNames = requiredExtensions.data();
        _instance = vk::raii::Instance(_context, createInfo);
    }

    std::vector<const char*> VulkanRenderer::getRequiredExtensions() const
    {
        uint32_t sdlExtensionCount = 0;
        auto sdlExtensions = SDL_Vulkan_GetInstanceExtensions(&sdlExtensionCount);

        if (!sdlExtensions)
        {
            throw std::runtime_error("Failed to get Vulkan instance extensions from SDL: " + std::string(SDL_GetError()));
        }

        std::vector extensions(sdlExtensions, sdlExtensions + sdlExtensionCount);
        if (_enableValidationLayers)
        {
            extensions.push_back(vk::EXTDebugUtilsExtensionName);
        }

        return extensions;
    }

    void VulkanRenderer::setupDebugMessenger()
    {
        if (!_enableValidationLayers) return;

        vk::DebugUtilsMessageSeverityFlagsEXT severityFlags(vk::DebugUtilsMessageSeverityFlagBitsEXT::eVerbose | vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning | vk::DebugUtilsMessageSeverityFlagBitsEXT::eError);
        vk::DebugUtilsMessageTypeFlagsEXT messageTypeFlags(vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral | vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance | vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation);
        vk::DebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfoEXT{};
        debugUtilsMessengerCreateInfoEXT.messageSeverity = severityFlags;
        debugUtilsMessengerCreateInfoEXT.messageType = messageTypeFlags;
        debugUtilsMessengerCreateInfoEXT.pfnUserCallback = &debugCallback;
        _debugMessenger = _instance.createDebugUtilsMessengerEXT(debugUtilsMessengerCreateInfoEXT);
    }

    VKAPI_ATTR vk::Bool32 VKAPI_CALL VulkanRenderer::debugCallback(vk::DebugUtilsMessageSeverityFlagBitsEXT severity, vk::DebugUtilsMessageTypeFlagsEXT type, const vk::DebugUtilsMessengerCallbackDataEXT* pCallbackData, void*)
    {
        if (severity & vk::DebugUtilsMessageSeverityFlagBitsEXT::eError || severity & vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning)
            CE_LOG_ERROR("validation layer: type " << to_string(type) << " msg: " << pCallbackData->pMessage);

        return vk::False;
    }
#pragma endregion Instance

    void VulkanRenderer::createSurface(SDL_Window* window)
    {
        VkSurfaceKHR surface{};
        if (!SDL_Vulkan_CreateSurface(window, *_instance, nullptr, &surface))
        {
            throw std::runtime_error("Failed to create Vulkan surface: " + std::string(SDL_GetError()));
        }
        _surface = vk::raii::SurfaceKHR(_instance, surface);
    }

    // Helper function
    static uint32_t ParseVkVersion(const char* version)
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

}


