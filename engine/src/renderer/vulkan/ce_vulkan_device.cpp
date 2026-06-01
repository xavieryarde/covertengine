#include "renderer/vulkan/ce_vulkan_device.hpp"

#include "renderer/vulkan/ce_vulkan_context.hpp"

namespace ce::renderer
{
    VulkanDevice::VulkanDevice()
        : _ctx{ nullptr }
	{
        _deviceExtensions = _requiredDeviceExtension;
		CE_LOG_DEBUG("Vulkan device constructor called");
	}

	VulkanDevice::~VulkanDevice()
	{
		CE_LOG_DEBUG("Vulkan device destructor called");
	}

	void VulkanDevice::init(VulkanContext& ctx)
	{
		_ctx = &ctx;
		pickPhysicalDevice();
        _ctx->_maxSupportedMsaa = getMaxUsableSampleCount();
        _ctx->_msaaSamples = resolveMsaaSamples(_ctx->_requestedMsaa);
        CE_LOG_INFO("MSAA configured: " << static_cast<int>(_ctx->_msaaSamples) << "x (max supported: " << static_cast<int>(_ctx->_maxSupportedMsaa) << "x)");
        createLogicalDevice();
	}

	vk::SampleCountFlagBits VulkanDevice::resolveMsaaSamples(MsaaSamples requested)
	{

		if (requested == MsaaSamples::Max)
		{
			return _ctx->_maxSupportedMsaa;
		}

		// Convert enum to sample count
		int requestedCount = static_cast<int>(requested);
		int maxCount = static_cast<int>(_ctx->_maxSupportedMsaa);

		if (requestedCount > maxCount)
		{
			CE_LOG_WARN("Requested MSAA " << requestedCount << "x exceeds hardware maximum " << maxCount << "x, falling back to " << maxCount << "x");
			return _ctx->_maxSupportedMsaa;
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
        std::vector<vk::raii::PhysicalDevice> devices = _ctx->_instance.enumeratePhysicalDevices();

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
                if (!supportsVulkan1_3)
                {
                    CE_LOG_DEBUG("Does not support 1.3");
                    return false;
                }
                  
                // Check if any of the queue families support graphics operations
                auto indices = findQueueFamilies(device, _ctx->_surface);
                bool supportsGraphics = indices.isComplete();
                if (!supportsGraphics)
                {
                    CE_LOG_DEBUG("Missing required queue families");
                    return false;
                }

                // Check if all required device extensions are available
                auto availableDeviceExtensions = device.enumerateDeviceExtensionProperties();
                bool supportsAllRequiredExtensions =
                    std::ranges::all_of(_requiredDeviceExtension,
                        [&availableDeviceExtensions](auto const& requiredDeviceExtension) {
                            return std::ranges::any_of(
                                availableDeviceExtensions,
                                [requiredDeviceExtension](auto const& availableDeviceExtension) {
                                    return strcmp(availableDeviceExtension.extensionName, requiredDeviceExtension) == 0;
                                });
                        });

                if (!supportsAllRequiredExtensions)
                {
                    CE_LOG_DEBUG("Missing required extensions");
                    return false;
                }

                // Check swap chain support
                auto swapChainSupport = querySwapChainSupport(device, _ctx->_surface);
                bool swapChainAdequate = !swapChainSupport.formats.empty() && !swapChainSupport.presentModes.empty();
                if (!swapChainAdequate)
                {
                    CE_LOG_DEBUG("Inadequate swap chain support");
                    return false;
                }

                auto features = device.getFeatures2<
                    vk::PhysicalDeviceFeatures2,
                    vk::PhysicalDeviceVulkan11Features,
                    vk::PhysicalDeviceVulkan13Features,
                    vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT,
                    vk::PhysicalDeviceRobustness2FeaturesEXT>();
                bool supportsRequiredFeatures = 
                    features.get<vk::PhysicalDeviceFeatures2>().features.samplerAnisotropy &&
                    features.get<vk::PhysicalDeviceFeatures2>().features.sampleRateShading &&
                    features.get<vk::PhysicalDeviceVulkan11Features>().shaderDrawParameters &&
                    features.get<vk::PhysicalDeviceVulkan13Features>().synchronization2 &&
                    features.get<vk::PhysicalDeviceVulkan13Features>().dynamicRendering &&
                    features.get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>().extendedDynamicState &&
                    features.get<vk::PhysicalDeviceRobustness2FeaturesEXT>().nullDescriptor;

				CE_LOG_DEBUG("Evaluating device: " << device.getProperties().deviceName);
				CE_LOG_DEBUG("Supports Vulkan 1.3: " << (supportsVulkan1_3 ? "Yes" : "No"));
				CE_LOG_DEBUG("Supports Graphics Queue: " << (supportsGraphics ? "Yes" : "No"));
				CE_LOG_DEBUG("Supports All Required Extensions: " << (supportsAllRequiredExtensions ? "Yes" : "No"));
				CE_LOG_DEBUG("Supports Required Features: " << (supportsRequiredFeatures ? "Yes" : "No"));

                return supportsVulkan1_3 && supportsGraphics && supportsAllRequiredExtensions && supportsRequiredFeatures;
            }
        );

        if (devIter != devices.end()) {
            _ctx->_physicalDevice = *devIter;
            _ctx->_queueFamilyIndices = findQueueFamilies(_ctx->_physicalDevice, _ctx->_surface);

            addSupportedOptionalExtensions();
        }
        else {
            throw std::runtime_error("failed to find a suitable GPU!");
        }
    }

    void VulkanDevice::createLogicalDevice() {


        // Create queue create info for each unique queue family
        std::vector<vk::DeviceQueueCreateInfo> queueCreateInfos;
        std::set uniqueQueueFamilies = {
          _ctx->_queueFamilyIndices._graphicsFamily.value(),
          _ctx->_queueFamilyIndices._presentFamily.value(),
          _ctx->_queueFamilyIndices._computeFamily.value(),
          _ctx->_queueFamilyIndices._transferFamily.value()
        };

        float queuePriority = 1.0f;
        for (uint32_t queueFamily : uniqueQueueFamilies)
        {
            vk::DeviceQueueCreateInfo queueCreateInfo{};
            queueCreateInfo.queueFamilyIndex = queueFamily;
            queueCreateInfo.queueCount = 1;
            queueCreateInfo.pQueuePriorities = &queuePriority;
            
            queueCreateInfos.push_back(queueCreateInfo);
        }

        // Query supported features before enabling them
        auto supportedFeatures = _ctx->_physicalDevice.getFeatures2<
            vk::PhysicalDeviceFeatures2,
            vk::PhysicalDeviceTimelineSemaphoreFeatures,
            vk::PhysicalDeviceVulkanMemoryModelFeatures,
            vk::PhysicalDeviceBufferDeviceAddressFeatures,
            vk::PhysicalDevice8BitStorageFeatures,
            vk::PhysicalDeviceVulkan11Features,
            vk::PhysicalDeviceVulkan13Features>();

        // Verify critical features are supported
        const auto& coreSupported = supportedFeatures.get<vk::PhysicalDeviceFeatures2>().features;
        const auto& timelineSupported = supportedFeatures.get<vk::PhysicalDeviceTimelineSemaphoreFeatures>();
        const auto& memoryModelSupported = supportedFeatures.get<vk::PhysicalDeviceVulkanMemoryModelFeatures>();
        const auto& bufferAddressSupported = supportedFeatures.get<vk::PhysicalDeviceBufferDeviceAddressFeatures>();
        const auto& storage8BitSupported = supportedFeatures.get<vk::PhysicalDevice8BitStorageFeatures>();
        const auto& vulkan11Supported = supportedFeatures.get<vk::PhysicalDeviceVulkan11Features>();
        const auto& vulkan13Supported = supportedFeatures.get<vk::PhysicalDeviceVulkan13Features>();

        // Check for required features
        if (!coreSupported.samplerAnisotropy ||
            !timelineSupported.timelineSemaphore ||
            !memoryModelSupported.vulkanMemoryModel ||
            !bufferAddressSupported.bufferDeviceAddress ||
            !vulkan11Supported.shaderDrawParameters ||
            !vulkan13Supported.dynamicRendering ||
            !vulkan13Supported.synchronization2)
        {
            throw std::runtime_error("Required Vulkan features not supported by physical device");
        }

        // Enable required features (now verified to be supported)
        auto features = _ctx->_physicalDevice.getFeatures2();
        features.features.samplerAnisotropy = vk::True;
        features.features.sampleRateShading = vk::True;
        features.features.depthBiasClamp = coreSupported.depthBiasClamp ? vk::True : vk::False;

        // Timeline semaphore features (required for synchronization2)
        vk::PhysicalDeviceTimelineSemaphoreFeatures timelineSemaphoreFeatures;
        timelineSemaphoreFeatures.timelineSemaphore = vk::True;

        // Vulkan memory model features (required for some shader operations)
        vk::PhysicalDeviceVulkanMemoryModelFeatures memoryModelFeatures;
        memoryModelFeatures.vulkanMemoryModel = vk::True;
        memoryModelFeatures.vulkanMemoryModelDeviceScope = memoryModelSupported.vulkanMemoryModelDeviceScope ? vk::True : vk::False;

        // Buffer device address features (required for some buffer operations)
        vk::PhysicalDeviceBufferDeviceAddressFeatures bufferDeviceAddressFeatures;
        bufferDeviceAddressFeatures.bufferDeviceAddress = vk::True;

        // 8-bit storage features (required for some shader storage operations)
        vk::PhysicalDevice8BitStorageFeatures storage8BitFeatures;
        storage8BitFeatures.storageBuffer8BitAccess = storage8BitSupported.storageBuffer8BitAccess ? vk::True : vk::False;

        // Enable Vulkan 1.3 features
        vk::PhysicalDeviceVulkan13Features vulkan13Features;
        vulkan13Features.dynamicRendering = vk::True;
        vulkan13Features.synchronization2 = vk::True;

        // Vulkan 1.1 features: shaderDrawParameters to satisfy SPIR-V DrawParameters capability
        vk::PhysicalDeviceVulkan11Features vulkan11Features{};
        vulkan11Features.shaderDrawParameters = vk::True;

        // Query extended feature support
        auto featureChain = _ctx->_physicalDevice.getFeatures2<
            vk::PhysicalDeviceFeatures2,
            vk::PhysicalDeviceDescriptorIndexingFeatures,
            vk::PhysicalDeviceRobustness2FeaturesEXT,
            vk::PhysicalDeviceAccelerationStructureFeaturesKHR,
            vk::PhysicalDeviceRayQueryFeaturesKHR>();

        const auto& coreFeaturesSupported = featureChain.get<vk::PhysicalDeviceFeatures2>().features;
        const auto& indexingFeaturesSupported = featureChain.get<vk::PhysicalDeviceDescriptorIndexingFeatures>();
        const auto& robust2Supported = featureChain.get<vk::PhysicalDeviceRobustness2FeaturesEXT>();
        const auto& accelerationStructureSupported = featureChain.get<vk::PhysicalDeviceAccelerationStructureFeaturesKHR>();
        const auto& rayQuerySupported = featureChain.get<vk::PhysicalDeviceRayQueryFeaturesKHR>();

        if (coreFeaturesSupported.shaderSampledImageArrayDynamicIndexing)
        {
            features.features.shaderSampledImageArrayDynamicIndexing = vk::True;
        }

       
        vk::PhysicalDeviceDescriptorIndexingFeatures indexingFeaturesEnable{};
        _ctx->_descriptorIndexingEnabled = false;
        
        if (indexingFeaturesSupported.shaderSampledImageArrayNonUniformIndexing)
        {
            indexingFeaturesEnable.shaderSampledImageArrayNonUniformIndexing = vk::True;
            _ctx->_descriptorIndexingEnabled = true;
        }

        if (_ctx->_descriptorIndexingEnabled)
        {
            if (indexingFeaturesSupported.descriptorBindingPartiallyBound)
            {
                indexingFeaturesEnable.descriptorBindingPartiallyBound = vk::True;
            }
            if (indexingFeaturesSupported.descriptorBindingUpdateUnusedWhilePending)
            {
                indexingFeaturesEnable.descriptorBindingUpdateUnusedWhilePending = vk::True;
            }
        }
        // Optionally enable UpdateAfterBind flags when supported (not strictly required for RQ textures)
        if (indexingFeaturesSupported.descriptorBindingSampledImageUpdateAfterBind)
            indexingFeaturesEnable.descriptorBindingSampledImageUpdateAfterBind = vk::True;
        if (indexingFeaturesSupported.descriptorBindingUniformBufferUpdateAfterBind)
            indexingFeaturesEnable.descriptorBindingUniformBufferUpdateAfterBind = vk::True;
        if (indexingFeaturesSupported.descriptorBindingUpdateUnusedWhilePending)
            indexingFeaturesEnable.descriptorBindingUpdateUnusedWhilePending = vk::True;

        // Helper to check if an extension is enabled (using string comparison)
        auto hasExtension = [&](const char* name)
            {
                return std::find_if(_deviceExtensions.begin(),
                    _deviceExtensions.end(),
                    [&](const char* ext)
                    {
                        return std::strcmp(ext, name) == 0;
                    }) != _deviceExtensions.end();
            };

        // Prepare Robustness2 features if the extension is enabled and device supports
        auto hasRobust2 = hasExtension(VK_EXT_ROBUSTNESS_2_EXTENSION_NAME);
        vk::PhysicalDeviceRobustness2FeaturesEXT robust2Enable{};
        if (hasRobust2)
        {
            if (robust2Supported.robustBufferAccess2)
                robust2Enable.robustBufferAccess2 = vk::True;
            if (robust2Supported.robustImageAccess2)
                robust2Enable.robustImageAccess2 = vk::True;
            if (robust2Supported.nullDescriptor)
                robust2Enable.nullDescriptor = vk::True;
        }

        // Prepare Acceleration Structure features if extension is enabled and supported
        auto hasAccelerationStructure = hasExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME);
        vk::PhysicalDeviceAccelerationStructureFeaturesKHR accelerationStructureEnable{};
        if (hasAccelerationStructure && accelerationStructureSupported.accelerationStructure)
        {
            accelerationStructureEnable.accelerationStructure = vk::True;
        }

        // Prepare Ray Query features if extension is enabled and supported
        auto hasRayQuery = hasExtension(VK_KHR_RAY_QUERY_EXTENSION_NAME);
        vk::PhysicalDeviceRayQueryFeaturesKHR rayQueryEnable{};
        if (hasRayQuery && rayQuerySupported.rayQuery)
        {
            rayQueryEnable.rayQuery = vk::True;
        }

        // Chain the feature structures together (build pNext chain explicitly)
        // Base
        features.pNext = &timelineSemaphoreFeatures;
        timelineSemaphoreFeatures.pNext = &memoryModelFeatures;
        memoryModelFeatures.pNext = &bufferDeviceAddressFeatures;
        bufferDeviceAddressFeatures.pNext = &storage8BitFeatures;
        storage8BitFeatures.pNext = &vulkan11Features; // link 1.1 first
        vulkan11Features.pNext = &vulkan13Features; // then 1.3 features

        // Build tail chain starting at Vulkan 1.3 features
        void** tailNext = reinterpret_cast<void**>(&vulkan13Features.pNext);
        if (_ctx->_descriptorIndexingEnabled)
        {
            *tailNext = &indexingFeaturesEnable;
            tailNext = reinterpret_cast<void**>(&indexingFeaturesEnable.pNext);
        }
        if (hasRobust2)
        {
            *tailNext = &robust2Enable;
            tailNext = reinterpret_cast<void**>(&robust2Enable.pNext);
        }

        if (hasAccelerationStructure)
        {
            *tailNext = &accelerationStructureEnable;
            tailNext = reinterpret_cast<void**>(&accelerationStructureEnable.pNext);
        }
        if (hasRayQuery)
        {
            *tailNext = &rayQueryEnable;
            tailNext = reinterpret_cast<void**>(&rayQueryEnable.pNext);
        }

        // Record which features ended up enabled (for runtime decisions/tutorial diagnostics)
        _ctx->_robustness2Enabled = hasRobust2 && (robust2Enable.robustBufferAccess2 == vk::True ||
            robust2Enable.robustImageAccess2 == vk::True ||
            robust2Enable.nullDescriptor == vk::True);

        _ctx->_dynamicRenderingLocalReadEnabled = false;
        _ctx->_shaderTileImageEnabled = false;

        _ctx->_accelerationStructureEnabled = hasAccelerationStructure && (accelerationStructureEnable.accelerationStructure == vk::True);
        _ctx->_rayQueryEnabled = hasRayQuery && (rayQueryEnable.rayQuery == vk::True);

        // One-time startup diagnostics (Ray Query + texture array indexing)
        static bool printedFeatureDiag = false;
        if (!printedFeatureDiag)
        {
            printedFeatureDiag = true;
            CE_LOG_DEBUG("[DeviceFeatures] shaderSampledImageArrayDynamicIndexing="
                << (features.features.shaderSampledImageArrayDynamicIndexing == vk::True ? "ON" : "OFF")
                << ", shaderSampledImageArrayNonUniformIndexing="
                << (indexingFeaturesEnable.shaderSampledImageArrayNonUniformIndexing == vk::True ? "ON" : "OFF")
                << ", descriptorIndexingEnabled="
                << (_ctx->_descriptorIndexingEnabled ? "true" : "false")
                << "\n");
        }

        vk::DeviceCreateInfo createInfo{};
        createInfo.pNext = &features;
        createInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
        createInfo.pQueueCreateInfos = queueCreateInfos.data();
        createInfo.enabledExtensionCount = static_cast<uint32_t>(_deviceExtensions.size());
        createInfo.ppEnabledExtensionNames = _deviceExtensions.data();
        createInfo.pEnabledFeatures = nullptr; 
        
        _ctx->_device = vk::raii::Device(_ctx->_physicalDevice, createInfo);

        _ctx->_graphicsQueue = vk::raii::Queue(_ctx->_device, _ctx->_queueFamilyIndices._graphicsFamily.value(), 0);
        _ctx->_presentQueue = vk::raii::Queue(_ctx->_device, _ctx->_queueFamilyIndices._presentFamily.value(), 0);
        _ctx->_computeQueue = vk::raii::Queue(_ctx->_device, _ctx->_queueFamilyIndices._computeFamily.value(), 0);
        _ctx->_transferQueue = vk::raii::Queue(_ctx->_device, _ctx->_queueFamilyIndices._transferFamily.value(), 0);

        vk::SemaphoreTypeCreateInfo timelineInfo{};
        timelineInfo.semaphoreType = vk::SemaphoreType::eTimeline;
        timelineInfo.initialValue = 0;

        vk::StructureChain<
            vk::SemaphoreCreateInfo,
            vk::SemaphoreTypeCreateInfo
        > timelineChain(
            vk::SemaphoreCreateInfo{},
            timelineInfo
        );

    }

    void VulkanDevice::addSupportedOptionalExtensions()
    {
            // Get available extensions
            auto availableExtensions = _ctx->_physicalDevice.enumerateDeviceExtensionProperties();

            // Build a set of available extension names for quick lookup
            std::set<std::string> avail;
            for (const auto& e : availableExtensions)
            {
                avail.insert(e.extensionName);
            }

            for (const auto& optionalExt : _optionalDeviceExtensions)
            {
                if (avail.contains(optionalExt))
                {
                    _deviceExtensions.push_back(optionalExt);
                    CE_LOG_DEBUG("Adding optional extension: " << optionalExt);
                }
            }
    }

    vk::SampleCountFlagBits VulkanDevice::getMaxUsableSampleCount()
    {
        vk::PhysicalDeviceProperties physicalDeviceProperties = _ctx->_physicalDevice.getProperties();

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