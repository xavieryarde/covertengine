#include "renderer/vulkan/ce_vulkan_device.hpp"

#include "renderer/vulkan/ce_vulkan_context.hpp"

namespace ce::renderer
{
    VulkanDevice::VulkanDevice()
        : _instance{ nullptr }
        , _surface{ nullptr }
        , _physicalDevice{ nullptr }
        , _logicalDevice{ nullptr }
        , _msaaSamples{ vk::SampleCountFlagBits::e1 }
        , _maxSupportedMsaa{ vk::SampleCountFlagBits::e1 }
		, _queue{ nullptr }
	{
		CE_LOG_DEBUG("Vulkan device constructor called");
	}

	VulkanDevice::~VulkanDevice()
	{
		CE_LOG_DEBUG("Vulkan device destructor called");
	}

	void VulkanDevice::init(const vk::raii::Instance& instance, const vk::raii::SurfaceKHR& surface, MsaaSamples requestedMsaa)
	{
		_instance = &instance;
		_surface = &surface;
		pickPhysicalDevice();
        _maxSupportedMsaa = getMaxUsableSampleCount();
        _msaaSamples = resolveMsaaSamples(requestedMsaa);
        CE_LOG_INFO("MSAA configured: " << static_cast<int>(_msaaSamples) << "x (max supported: " << static_cast<int>(_maxSupportedMsaa) << "x)");
        createLogicalDevice();
	}

	vk::SampleCountFlagBits VulkanDevice::resolveMsaaSamples(MsaaSamples requested)
	{

		if (requested == MsaaSamples::Max)
		{
			return _maxSupportedMsaa;
		}

		// Convert enum to sample count
		int requestedCount = static_cast<int>(requested);
		int maxCount = static_cast<int>(_maxSupportedMsaa);

		if (requestedCount > maxCount)
		{
			CE_LOG_WARN("Requested MSAA " << requestedCount << "x exceeds hardware maximum " << maxCount << "x, falling back to " << maxCount << "x");
			return _maxSupportedMsaa;
		}

		switch (requestedCount)
		{
			case 1:  return vk::SampleCountFlagBits::e1;
			case 2:  return vk::SampleCountFlagBits::e2;
			case 4:  return vk::SampleCountFlagBits::e4;
			case 8:  return vk::SampleCountFlagBits::e8;
			case 16: return vk::SampleCountFlagBits::e16;
			case 32: return vk::SampleCountFlagBits::e32;
			case 64: return vk::SampleCountFlagBits::e64;
			default:
				CE_LOG_WARN("Invalid MSAA sample count " << requestedCount << ", using 1x");
				return vk::SampleCountFlagBits::e1;
		}
	}

	void VulkanDevice::pickPhysicalDevice()
    {
        std::vector<vk::raii::PhysicalDevice> devices = _instance->enumeratePhysicalDevices();

        std::ranges::sort(devices, [](auto const& a, auto const& b) {
            auto aType = a.getProperties().deviceType;
            auto bType = b.getProperties().deviceType;
            // Discrete > Integrated > Virtual > CPU > Other
            auto priority = [](vk::PhysicalDeviceType type) {
                switch (type) {
                case vk::PhysicalDeviceType::eDiscreteGpu: return 0;
                case vk::PhysicalDeviceType::eIntegratedGpu: return 1;
                case vk::PhysicalDeviceType::eVirtualGpu: return 2;
                case vk::PhysicalDeviceType::eCpu: return 3;
                default: return 4;
                }
                };
            return priority(aType) < priority(bType);
            });

        const auto devIter = std::ranges::find_if(
            devices,
            [&](auto const& device) {
                // Check if the device supports the Vulkan 1.3 API version
                bool supportsVulkan1_3 = device.getProperties().apiVersion >= VK_API_VERSION_1_3;

                // Check if any of the queue families support graphics operations
                auto queueFamilies = device.getQueueFamilyProperties();
                bool supportsGraphics =
                    std::ranges::any_of(queueFamilies, [](auto const& qfp) {
                    return !!(qfp.queueFlags & vk::QueueFlagBits::eGraphics);
                        });

                // Check if all required device extensions are available
                auto availableDeviceExtensions = device.enumerateDeviceExtensionProperties();
                bool supportsAllRequiredExtensions =
                    std::ranges::all_of(requiredDeviceExtension,
                        [&availableDeviceExtensions](auto const& requiredDeviceExtension) {
                            return std::ranges::any_of(
                                availableDeviceExtensions,
                                [requiredDeviceExtension](auto const& availableDeviceExtension) {
                                    return strcmp(availableDeviceExtension.extensionName, requiredDeviceExtension) == 0;
                                });
                        });

                auto features = device.template getFeatures2<
                    vk::PhysicalDeviceFeatures2,
                    vk::PhysicalDeviceVulkan11Features,
                    vk::PhysicalDeviceVulkan13Features,
                    vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT,
                    vk::PhysicalDeviceRobustness2FeaturesEXT>();
                bool supportsRequiredFeatures = 
                    features.template get<vk::PhysicalDeviceFeatures2>().features.samplerAnisotropy &&
                    features.template get<vk::PhysicalDeviceFeatures2>().features.sampleRateShading &&
                    features.template get<vk::PhysicalDeviceVulkan11Features>().shaderDrawParameters &&
                    features.template get<vk::PhysicalDeviceVulkan13Features>().synchronization2 &&
                    features.template get<vk::PhysicalDeviceVulkan13Features>().dynamicRendering &&
                    features.template get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>().extendedDynamicState &&
                    features.template get<vk::PhysicalDeviceRobustness2FeaturesEXT>().nullDescriptor;

				CE_LOG_DEBUG("Evaluating device: " << device.getProperties().deviceName);
				CE_LOG_DEBUG("Supports Vulkan 1.3: " << (supportsVulkan1_3 ? "Yes" : "No"));
				CE_LOG_DEBUG("Supports Graphics Queue: " << (supportsGraphics ? "Yes" : "No"));
				CE_LOG_DEBUG("Supports All Required Extensions: " << (supportsAllRequiredExtensions ? "Yes" : "No"));
				CE_LOG_DEBUG("Supports Required Features: " << (supportsRequiredFeatures ? "Yes" : "No"));

                return supportsVulkan1_3 && supportsGraphics && supportsAllRequiredExtensions && supportsRequiredFeatures;
            }
        );

        if (devIter != devices.end()) {
            _physicalDevice = *devIter;
        }
        else {
            throw std::runtime_error("failed to find a suitable GPU!");
        }
    }

    void VulkanDevice::createLogicalDevice() {
        std::vector<vk::QueueFamilyProperties> queueFamilyProperties = _physicalDevice.getQueueFamilyProperties();

        // get the first index into queueFamilyProperties which supports both graphics and present
        for (uint32_t qfpIndex = 0; qfpIndex < queueFamilyProperties.size(); qfpIndex++)
        {
            if ((queueFamilyProperties[qfpIndex].queueFlags & vk::QueueFlagBits::eGraphics) &&
                _physicalDevice.getSurfaceSupportKHR(qfpIndex, *_surface))
            {
                // found a queue family that supports both graphics and present
                _queueIndex = qfpIndex;
                break;
            }
        }
        if (_queueIndex == ~0)
        {
            throw std::runtime_error("Could not find a queue for graphics and present -> terminating");
        }

        // query for Vulkan 1.3 features
        vk::PhysicalDeviceFeatures2 features2{};
        features2.features.samplerAnisotropy = VK_TRUE;
        features2.features.sampleRateShading = VK_TRUE;

        vk::PhysicalDeviceVulkan11Features vulkan11Features{};
        vulkan11Features.shaderDrawParameters = VK_TRUE;

        vk::PhysicalDeviceVulkan13Features vulkan13Features{};
		vulkan13Features.synchronization2 = VK_TRUE;
        vulkan13Features.dynamicRendering = VK_TRUE;

        vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT extendedDynamicStateFeatures{};
        extendedDynamicStateFeatures.extendedDynamicState = VK_TRUE;

        vk::PhysicalDeviceRobustness2FeaturesEXT robustness2{};
        robustness2.nullDescriptor = VK_TRUE;

        // Chain the features together
        vk::StructureChain<vk::PhysicalDeviceFeatures2, vk::PhysicalDeviceVulkan11Features, vk::PhysicalDeviceVulkan13Features, vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT, vk::PhysicalDeviceRobustness2FeaturesEXT> featureChain
        {
            features2,
            vulkan11Features,
            vulkan13Features,
            extendedDynamicStateFeatures,
            robustness2
        };

        // create a Device
        float queuePriority = 0.0f;
        vk::DeviceQueueCreateInfo deviceQueueCreateInfo{};
        deviceQueueCreateInfo.queueFamilyIndex = _queueIndex;
        deviceQueueCreateInfo.queueCount = 1;
        deviceQueueCreateInfo.pQueuePriorities = &queuePriority;

        vk::DeviceCreateInfo deviceCreateInfo{};
        deviceCreateInfo.pNext = &featureChain.get<vk::PhysicalDeviceFeatures2>();
        deviceCreateInfo.queueCreateInfoCount = 1;
        deviceCreateInfo.pQueueCreateInfos = &deviceQueueCreateInfo;
        deviceCreateInfo.enabledExtensionCount = static_cast<uint32_t>(requiredDeviceExtension.size());
        deviceCreateInfo.ppEnabledExtensionNames = requiredDeviceExtension.data();

        _logicalDevice = vk::raii::Device(_physicalDevice, deviceCreateInfo);
        _queue = vk::raii::Queue(_logicalDevice, _queueIndex, 0);
    }

    vk::SampleCountFlagBits VulkanDevice::getMaxUsableSampleCount()
    {
        vk::PhysicalDeviceProperties physicalDeviceProperties = _physicalDevice.getProperties();

        vk::SampleCountFlags counts = physicalDeviceProperties.limits.framebufferColorSampleCounts & physicalDeviceProperties.limits.framebufferDepthSampleCounts;
        if (counts & vk::SampleCountFlagBits::e64)
        {
            return vk::SampleCountFlagBits::e64;
        }
        if (counts & vk::SampleCountFlagBits::e32)
        {
            return vk::SampleCountFlagBits::e32;
        }
        if (counts & vk::SampleCountFlagBits::e16)
        {
            return vk::SampleCountFlagBits::e16;
        }
        if (counts & vk::SampleCountFlagBits::e8)
        {
            return vk::SampleCountFlagBits::e8;
        }
        if (counts & vk::SampleCountFlagBits::e4)
        {
            return vk::SampleCountFlagBits::e4;
        }
        if (counts & vk::SampleCountFlagBits::e2)
        {
            return vk::SampleCountFlagBits::e2;
        }

        return vk::SampleCountFlagBits::e1;
    }
}