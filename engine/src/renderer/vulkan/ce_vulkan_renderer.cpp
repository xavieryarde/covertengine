#include "renderer/vulkan/ce_vulkan_renderer.hpp"
#include "ce_vulkan_utils.hpp"
#include "platform/ce_filesystem.hpp"
#include "platform/ce_window.hpp"

namespace ce::renderer
{
    VulkanRenderer::VulkanRenderer(ce::platform::Window* window)
        : Renderer(window)
        , _semaphoreIndex{ 0 }
        , _framebufferResized{ false }
        , _config{}
        , _ctx{}
        , _context{}
        , _ceDevice{}
        , _ceSwapChain{}
        , _cePipeline{}
        , _ceCommandPool{}
        , _ceBuffer{}
        , _ceSynchronization{}
    {

    }

    VulkanRenderer::~VulkanRenderer()
    {

        _renderObjects.clear();

        _ctx._depthImageView = nullptr;
        _ctx._colorImageView = nullptr;

        CE_LOG_DEBUG("Vulkan renderer destructor called");
    }

    void VulkanRenderer::cleanUp()
    {
        _ctx._device.waitIdle();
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
        _ctx._instance = vk::raii::Instance(_context, createInfo);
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
        _ctx._debugMessenger = _ctx._instance.createDebugUtilsMessengerEXT(debugUtilsMessengerCreateInfoEXT);
    }

    VKAPI_ATTR vk::Bool32 VKAPI_CALL VulkanRenderer::debugCallback(vk::DebugUtilsMessageSeverityFlagBitsEXT severity, vk::DebugUtilsMessageTypeFlagsEXT type, const vk::DebugUtilsMessengerCallbackDataEXT* pCallbackData, void*)
    {
        if (severity & vk::DebugUtilsMessageSeverityFlagBitsEXT::eError || severity & vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning)
            CE_LOG_ERROR("validation layer: type " << to_string(type) << " msg: " << pCallbackData->pMessage);

        return vk::False;
    }
#pragma endregion Instance

    void VulkanRenderer::init(const RendererConfig& config)
    {
        CE_LOG_INFO("Initializing Vulkan renderer");
        _config = config;

        assert(_window != nullptr); auto* sdlWindow = _window->getWindow<SDL_Window*>(); assert(sdlWindow != nullptr);
        auto k = std::string(_window->getAppName());
        CE_LOG_INFO("K: " + k);
        // Create Vulkan instance
        createInstance();
        CE_LOG_INFO("Vulkan instance initialized");

        // Create Vulkan surface
        createSurface(_window->getWindow<SDL_Window*>());
        CE_LOG_INFO("initialized SDL Vulkan surface");

        // Create Vulkan device 
        _ceDevice.init(_ctx);
        CE_LOG_INFO("Vulkan device initialized");

        // Create Vulkan swapchain
        int w{}, h{};
        _window->getWindowSizeInPixels(&w, &h);
        _ceSwapChain.init(_ctx, w, h);
        CE_LOG_INFO("Vulkan swapchain initialized");

        // Create Vulkan Pipeline 
        _cePipeline.init(_ctx);
        CE_LOG_INFO("Vulkan pipeline initialized");

        // Create Vulkan Command Pool
        _ceCommandPool.init(_ctx);
        CE_LOG_INFO("Vulkan command pool initialized");

        // Create Vulkan Buffers
        _ceBuffer.init(_ctx);
        CE_LOG_INFO("Vulkan buffer initialized");

        createColorResources();
        createDepthResources();

        // Create Vulkan Synchronization
        _ceSynchronization.init(_ctx);
        CE_LOG_INFO("Vulkan synchronization initialized");
    }

    void VulkanRenderer::createSurface(SDL_Window* window)
    {
        VkSurfaceKHR surface{};
        if (!SDL_Vulkan_CreateSurface(window, *_ctx._instance, nullptr, &surface))
        {
            throw std::runtime_error("Failed to create Vulkan surface: " + std::string(SDL_GetError()));
        }
        _ctx._surface = vk::raii::SurfaceKHR(_ctx._instance, surface);
    }

    vk::Format VulkanRenderer::findSupportedFormat(const std::vector<vk::Format>& candidates, vk::ImageTiling tiling, vk::FormatFeatureFlags features)
    {
        auto formatIt = std::ranges::find_if(candidates, [&](auto const format)
            {
                vk::FormatProperties props = _ctx._physicalDevice.getFormatProperties(format);
                return (((tiling == vk::ImageTiling::eLinear) && ((props.linearTilingFeatures & features) == features)) ||
                    ((tiling == vk::ImageTiling::eOptimal) && ((props.optimalTilingFeatures & features) == features)));
            });
        if (formatIt == candidates.end())
        {
            throw std::runtime_error("failed to find supported format!");
        }
        return *formatIt;
    }

    vk::Format VulkanRenderer::findDepthFormat()
    {
        return findSupportedFormat(
            { vk::Format::eD32Sfloat, vk::Format::eD32SfloatS8Uint, vk::Format::eD24UnormS8Uint },
            vk::ImageTiling::eOptimal,
            vk::FormatFeatureFlagBits::eDepthStencilAttachment);
    }

    bool VulkanRenderer::hasStencilComponent(vk::Format format)
    {
        return format == vk::Format::eD32SfloatS8Uint || format == vk::Format::eD24UnormS8Uint;
    }

    void VulkanRenderer::createColorResources()
    {
        vk::Format colorFormat = _ctx._swapChainSurfaceFormat.format;

        _ctx._colorImage = _ctx._memAllocator.createImage(
            _ctx._swapChainExtent.width, _ctx._swapChainExtent.height, 1,
            _ctx._msaaSamples, colorFormat, vk::ImageTiling::eOptimal,
            vk::ImageUsageFlagBits::eTransientAttachment | vk::ImageUsageFlagBits::eColorAttachment,
            VMA_MEMORY_USAGE_AUTO, VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT, "color-image");

        _ctx._colorImageView = _ceBuffer.createImageView(_ctx._colorImage.image(), colorFormat, vk::ImageAspectFlagBits::eColor, 1);
    }

    void VulkanRenderer::createDepthResources()
    {
        vk::Format depthFormat = findDepthFormat();

        _ctx._depthImage = _ctx._memAllocator.createImage(
            _ctx._swapChainExtent.width, _ctx._swapChainExtent.height, 1,
            _ctx._msaaSamples, depthFormat, vk::ImageTiling::eOptimal,
            vk::ImageUsageFlagBits::eDepthStencilAttachment,
            VMA_MEMORY_USAGE_AUTO, VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT, "depth-image");

        _ctx._depthImageView = _ceBuffer.createImageView(_ctx._depthImage.image(), depthFormat, vk::ImageAspectFlagBits::eDepth, 1);
    }

    size_t VulkanRenderer::createRenderObject()
    {
        size_t id = _nextObjectId++;
        _renderObjects[id] = RenderObjectData{};
        CE_LOG_DEBUG("Created render object with ID: " << id);
        return id;
    }

    void VulkanRenderer::destroyRenderObject(size_t id)
    {
        auto it = _renderObjects.find(id);
        if (it == _renderObjects.end())
        {
            CE_LOG_WARN("Attempted to destroy non-existent render object: " << id);
            return;
        }

        // Wait for device idle before destroying resources
        _ctx._device.waitIdle();

        _renderObjects.erase(it);
        CE_LOG_DEBUG("Destroyed render object with ID: " << id);
    }

    RenderObjectData* VulkanRenderer::getRenderObject(size_t id)
    {
        auto it = _renderObjects.find(id);
        return (it != _renderObjects.end()) ? &it->second : nullptr;
    }

    const RenderObjectData* VulkanRenderer::getRenderObject(size_t id) const
    {
        auto it = _renderObjects.find(id);
        return (it != _renderObjects.end()) ? &it->second : nullptr;
    }

    void VulkanRenderer::loadShader(size_t id, const std::string& shaderPath, const MaterialSettings& settings)
    {
        auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("loadShader: Invalid render object ID: " << id);
            return;
        }

        if (obj->vertexFormat.vertexSize == 0)
        {
            CE_LOG_ERROR("loadShader: Vertex format not set for object " << id << ". Call setVertices() or setVertexFormat() first.");
            return;
        }

        obj->materialSettings = settings;
        obj->shaderPath = shaderPath;
        obj->usesSeparateShaders = false;

        fs::path path{ (ce::platform::FileSystem::GetInstance().GetShadersDirectory() / fs::path(shaderPath)).make_preferred() };
        vk::Format depthFormat = findDepthFormat();

        // Create custom descriptor set layout if we have registered bindings
        const vk::DescriptorSetLayout* layoutToUse = nullptr;
        if (!obj->uboBindings.empty() || !obj->textureBindings.empty())
        {
            // Build bindings list from all registered bindings
            std::vector<vk::DescriptorSetLayoutBinding> bindings;

            // Add all registered UBO bindings
            for (const auto& ubo : obj->uboBindings)
            {
                bindings.emplace_back(ubo.binding, vk::DescriptorType::eUniformBuffer, 1, toVkShaderStageFlags(ubo.stages), nullptr);
            }

            // Add all registered texture bindings
            for (const auto& tex : obj->textureBindings)
            {
                bindings.emplace_back(tex.binding, vk::DescriptorType::eCombinedImageSampler, 1, toVkShaderStageFlags(tex.stages), nullptr);
            }

            // Create custom layout
            vk::DescriptorSetLayoutCreateInfo layoutInfo{};
            layoutInfo.bindingCount = static_cast<uint32_t>(bindings.size());
            layoutInfo.pBindings = bindings.data();
            obj->customDescriptorSetLayout = vk::raii::DescriptorSetLayout(_ctx._device, layoutInfo);
            layoutToUse = &*obj->customDescriptorSetLayout;
        }

        // Create pipeline for this object
        VulkanPipeline tempPipeline;
        tempPipeline.init(_ctx);

        // Pass push constant range if configured
        std::optional<vk::PushConstantRange> pushRange = std::nullopt;
        if (obj->hasPushConstants)
        {
            pushRange = obj->pushConstantRange;
        }

        // Use vertex format from object 
        tempPipeline.createGraphicsPipeline(path.string(), depthFormat, obj->vertexFormat, settings, pushRange, layoutToUse);

        obj->pipeline = std::move(const_cast<vk::raii::Pipeline&>(_ctx._graphicsPipeline));
        obj->pipelineLayout = std::move(const_cast<vk::raii::PipelineLayout&>(_ctx._pipelineLayout));
    }


    void VulkanRenderer::loadShader(size_t id, const std::string& vertexPath, const std::string& fragmentPath, const MaterialSettings& settings)
    {
        auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("loadShader: Invalid render object ID: " << id);
            return;
        }

        if (obj->vertexFormat.vertexSize == 0)
        {
            CE_LOG_ERROR("loadShader: Vertex format not set for object " << id << ". Call setVertices() or setVertexFormat() first.");
            return;
        }

        obj->materialSettings = settings;
        obj->vertexShaderPath = vertexPath;
        obj->fragmentShaderPath = fragmentPath;
        obj->usesSeparateShaders = true;

        fs::path vertPath{ (ce::platform::FileSystem::GetInstance().GetShadersDirectory() / fs::path(vertexPath)).make_preferred() };
        fs::path fragPath{ (ce::platform::FileSystem::GetInstance().GetShadersDirectory() / fs::path(fragmentPath)).make_preferred() };
        vk::Format depthFormat = findDepthFormat();

        // Create custom descriptor set layout if we have registered bindings
        const vk::DescriptorSetLayout* layoutToUse = nullptr;
        if (!obj->uboBindings.empty() || !obj->textureBindings.empty())
        {

            std::vector<vk::DescriptorSetLayoutBinding> bindings;

            // Add all registered UBO bindings
            for (const auto& ubo : obj->uboBindings)
            {
                bindings.emplace_back(ubo.binding, vk::DescriptorType::eUniformBuffer, 1, toVkShaderStageFlags(ubo.stages), nullptr);
            }

            // Add all registered texture bindings
            for (const auto& tex : obj->textureBindings)
            {
                bindings.emplace_back(tex.binding, vk::DescriptorType::eCombinedImageSampler, 1, toVkShaderStageFlags(tex.stages), nullptr);
            }

            // Create custom layout
            vk::DescriptorSetLayoutCreateInfo layoutInfo{};
            layoutInfo.bindingCount = static_cast<uint32_t>(bindings.size());
            layoutInfo.pBindings = bindings.data();
            obj->customDescriptorSetLayout = vk::raii::DescriptorSetLayout(_ctx._device, layoutInfo);
            layoutToUse = &*obj->customDescriptorSetLayout;
        }

        VulkanPipeline tempPipeline;
        tempPipeline.init(_ctx);

        // Pass push constant range if configured
        std::optional<vk::PushConstantRange> pushRange = std::nullopt;
        if (obj->hasPushConstants)
        {
            pushRange = obj->pushConstantRange;
        }

        // Use vertex format from object
        tempPipeline.createGraphicsPipeline(vertPath.string(), fragPath.string(), depthFormat, obj->vertexFormat, settings, pushRange, layoutToUse);

        obj->pipeline = std::move(const_cast<vk::raii::Pipeline&>(_ctx._graphicsPipeline));
        obj->pipelineLayout = std::move(const_cast<vk::raii::PipelineLayout&>(_ctx._pipelineLayout));
    }

    void VulkanRenderer::setVerticesImpl(size_t id, const void* vertexData, uint32_t vertexCount, const VertexFormat& format)
    {
        auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("setVertices: Invalid render object ID: " << id);
            return;
        }

        obj->vertexFormat = format;

        vk::DeviceSize bufferSize = format.vertexSize * vertexCount;

        VulkanAllocator::BufferAllocation stagingBuffer = _ctx._memAllocator.createBuffer(
            bufferSize, vk::BufferUsageFlagBits::eTransferSrc, VMA_MEMORY_USAGE_AUTO,
            VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
            "render-object-vertex-staging");

        _ctx._memAllocator.upload(stagingBuffer, vertexData, bufferSize);

        obj->vertexBuffer = _ctx._memAllocator.createBuffer(
            bufferSize, vk::BufferUsageFlagBits::eTransferDst | vk::BufferUsageFlagBits::eVertexBuffer,
            VMA_MEMORY_USAGE_AUTO, 0, "render-object-vertex-buffer");
        obj->vertexCount = vertexCount;

        vk::CommandBufferAllocateInfo cmdAllocInfo{};
        cmdAllocInfo.commandPool = _ctx._commandPool;
        cmdAllocInfo.level = vk::CommandBufferLevel::ePrimary;
        cmdAllocInfo.commandBufferCount = 1;

        vk::raii::CommandBuffer cmdBuffer = std::move(_ctx._device.allocateCommandBuffers(cmdAllocInfo).front());
        cmdBuffer.begin({ vk::CommandBufferUsageFlagBits::eOneTimeSubmit });
        cmdBuffer.copyBuffer(stagingBuffer.buffer(), obj->vertexBuffer.buffer(), vk::BufferCopy(0, 0, bufferSize));
        cmdBuffer.end();

        vk::SubmitInfo submitInfo{};
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &*cmdBuffer;
        _ctx._graphicsQueue.submit(submitInfo, nullptr);
        _ctx._graphicsQueue.waitIdle();

    }

    void VulkanRenderer::setVertexFormat(size_t id, const VertexFormat& format)
    {
        auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("setVertexFormat: Invalid render object ID: " << id);
            return;
        }
        obj->vertexFormat = format;
        CE_LOG_DEBUG("Set vertex format for object " << id << ": vertexSize=" << format.vertexSize << " supportsTextures=" << format.supportsTextures);
    }

    void VulkanRenderer::setVerticesRaw(size_t id, const void* vertexData, uint32_t vertexCount)
    {
        auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("setVerticesRaw: Invalid render object ID: " << id);
            return;
        }

        if (obj->vertexFormat.vertexSize == 0)
        {
            CE_LOG_ERROR("setVerticesRaw: Vertex format not set for object " << id);
            return;
        }

        vk::DeviceSize bufferSize = obj->vertexFormat.vertexSize * vertexCount;

        VulkanAllocator::BufferAllocation stagingBuffer = _ctx._memAllocator.createBuffer(
            bufferSize, vk::BufferUsageFlagBits::eTransferSrc, VMA_MEMORY_USAGE_AUTO,
            VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
            "render-object-vertex-staging");

        _ctx._memAllocator.upload(stagingBuffer, vertexData, bufferSize);

        obj->vertexBuffer = _ctx._memAllocator.createBuffer(
            bufferSize, vk::BufferUsageFlagBits::eTransferDst | vk::BufferUsageFlagBits::eVertexBuffer,
            VMA_MEMORY_USAGE_AUTO, 0, "render-object-vertex-buffer");

        obj->vertexCount = vertexCount;

        vk::CommandBufferAllocateInfo cmdAllocInfo{};
        cmdAllocInfo.commandPool = _ctx._commandPool;
        cmdAllocInfo.level = vk::CommandBufferLevel::ePrimary;
        cmdAllocInfo.commandBufferCount = 1;

        vk::raii::CommandBuffer cmdBuffer = std::move(_ctx._device.allocateCommandBuffers(cmdAllocInfo).front());
        cmdBuffer.begin({ vk::CommandBufferUsageFlagBits::eOneTimeSubmit });
        cmdBuffer.copyBuffer(stagingBuffer.buffer(), obj->vertexBuffer.buffer(), vk::BufferCopy(0, 0, bufferSize));
        cmdBuffer.end();

        vk::SubmitInfo submitInfo{};
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &*cmdBuffer;
        _ctx._graphicsQueue.submit(submitInfo, nullptr);
        _ctx._graphicsQueue.waitIdle();
    }

    void VulkanRenderer::setIndices(size_t id, const std::vector<uint32_t>& indices)
    {
        auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("setIndices: Invalid render object ID: " << id);
            return;
        }

        vk::DeviceSize bufferSize = sizeof(indices[0]) * indices.size();

        VulkanAllocator::BufferAllocation stagingBuffer = _ctx._memAllocator.createBuffer(
            bufferSize, vk::BufferUsageFlagBits::eTransferSrc, VMA_MEMORY_USAGE_AUTO,
            VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
            "render-object-index-staging");

        _ctx._memAllocator.upload(stagingBuffer, indices.data(), bufferSize);

        obj->indexBuffer = _ctx._memAllocator.createBuffer(
            bufferSize, vk::BufferUsageFlagBits::eTransferDst | vk::BufferUsageFlagBits::eIndexBuffer,
            VMA_MEMORY_USAGE_AUTO, 0, "render-object-index-buffer");
        obj->indexCount = static_cast<uint32_t>(indices.size());

        vk::CommandBufferAllocateInfo cmdAllocInfo{};
        cmdAllocInfo.commandPool = _ctx._commandPool;
        cmdAllocInfo.level = vk::CommandBufferLevel::ePrimary;
        cmdAllocInfo.commandBufferCount = 1;

        vk::raii::CommandBuffer cmdBuffer = std::move(_ctx._device.allocateCommandBuffers(cmdAllocInfo).front());
        cmdBuffer.begin({ vk::CommandBufferUsageFlagBits::eOneTimeSubmit });
        cmdBuffer.copyBuffer(stagingBuffer.buffer(), obj->indexBuffer.buffer(), vk::BufferCopy(0, 0, bufferSize));
        cmdBuffer.end();

        vk::SubmitInfo submitInfo{};
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &*cmdBuffer;
        _ctx._graphicsQueue.submit(submitInfo, nullptr);
        _ctx._graphicsQueue.waitIdle();
    }

    void VulkanRenderer::configurePushConstants(size_t id, ShaderStageFlags stages, uint32_t offset, uint32_t size)
    {
        auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("configurePushConstants: Invalid render object ID: " << id);
            return;
        }

        obj->pushConstantRange.stageFlags = toVkShaderStageFlags(stages);
        obj->pushConstantRange.offset = offset;
        obj->pushConstantRange.size = size;
        obj->hasPushConstants = true;
        obj->pushConstantData.resize(size, 0);

        CE_LOG_DEBUG("Configured push constants for object " << id << ": size=" << size << " stages=" << static_cast<uint32_t>(stages));
    }

    void VulkanRenderer::setPushConstants(size_t id, uint32_t offset, uint32_t size, const void* data)
    {
        auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("setPushConstants: Invalid render object ID: " << id);
            return;
        }

        if (!obj->hasPushConstants)
        {
            CE_LOG_WARN("setPushConstants: Push constants not configured for object " << id);
            return;
        }

        if (offset + size > obj->pushConstantData.size())
        {
            CE_LOG_ERROR("setPushConstants: Size exceeds push constant range");
            return;
        }

        memcpy(obj->pushConstantData.data() + offset, data, size);
    }

    void VulkanRenderer::registerUBO(size_t id, uint32_t binding, size_t size, ShaderStageFlags stages, const std::string& name, bool isStatic)
    {
        auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("registerUBO: Invalid render object ID: " << id);
            return;
        }

        // Check if binding already exists
        for (auto& ubo : obj->uboBindings)
        {
            if (ubo.binding == binding)
            {
                CE_LOG_WARN("registerUBO: Binding " << binding << " already registered, updating");
                ubo.size = size;
                ubo.stages = stages;
                ubo.name = name;
                ubo.isStatic = isStatic;
                return;
            }
        }

        UBOBinding uboBinding{};
        uboBinding.binding = binding;
        uboBinding.size = size;
        uboBinding.stages = stages;
        uboBinding.name = name.empty() ? "UBO_" + std::to_string(binding) : name;
        uboBinding.isStatic = isStatic;

        std::vector<VulkanAllocator::BufferAllocation> buffers;
        buffers.reserve(MAX_FRAMES_IN_FLIGHT);


        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
        {
            buffers.emplace_back(_ctx._memAllocator.createBuffer(
                static_cast<vk::DeviceSize>(size), vk::BufferUsageFlagBits::eUniformBuffer,
                VMA_MEMORY_USAGE_AUTO,
                VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
                "ubo-" + uboBinding.name + "-frame" + std::to_string(i)));
        }

        obj->uboBindings.push_back(uboBinding);
        obj->dynamicUniformBuffers.push_back(std::move(buffers));

        CE_LOG_DEBUG("Registered UBO for object " << id << ": binding=" << binding << " size=" << size << " name=" << uboBinding.name);
    }

    void VulkanRenderer::updateUBO(size_t id, uint32_t binding, const void* data)
    {
        auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("updateUBO: Invalid render object ID: " << id);
            return;
        }

        // Find the binding
        size_t bindingIndex = SIZE_MAX;
        bool isStatic = false;
        for (size_t i = 0; i < obj->uboBindings.size(); i++)
        {
            if (obj->uboBindings[i].binding == binding)
            {
                bindingIndex = i;
                isStatic = obj->uboBindings[i].isStatic;
                break;
            }
        }

        if (bindingIndex == SIZE_MAX)
        {
            CE_LOG_ERROR("updateUBO: Binding " << binding << " not registered for object " << id);
            return;
        }

        // If static, update all frames in flight; otherwise update current frame
        if (isStatic)
        {
            for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
            {
                updateUBO(id, binding, i, data);
            }
        }
        else
        {
            // Use current frame index automatically
            uint32_t frameIndex = _ctx._currentFrame;
            updateUBO(id, binding, frameIndex, data);
        }
    }

    void VulkanRenderer::updateUBO(size_t id, uint32_t binding, uint32_t frameIndex, const void* data)
    {
        auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("updateUBO: Invalid render object ID: " << id);
            return;
        }

        // Find the binding
        size_t bindingIndex = SIZE_MAX;
        for (size_t i = 0; i < obj->uboBindings.size(); i++)
        {
            if (obj->uboBindings[i].binding == binding)
            {
                bindingIndex = i;
                break;
            }
        }

        if (bindingIndex == SIZE_MAX)
        {
            CE_LOG_ERROR("updateUBO: Binding " << binding << " not registered for object " << id);
            return;
        }

        if (frameIndex >= obj->dynamicUniformBuffers[bindingIndex].size())
        {
            CE_LOG_ERROR("updateUBO: Invalid frame index " << frameIndex);
            return;
        }

        size_t size = obj->uboBindings[bindingIndex].size;
        _ctx._memAllocator.upload(obj->dynamicUniformBuffers[bindingIndex][frameIndex], data, size);
    }

    void VulkanRenderer::registerTexture(size_t id, uint32_t binding, ShaderStageFlags stages, const std::string& name)
    {
        auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("registerTexture: Invalid render object ID: " << id);
            return;
        }

        // Check if binding already exists
        for (auto& tex : obj->textureBindings)
        {
            if (tex.binding == binding)
            {
                CE_LOG_WARN("registerTexture: Binding " << binding << " already registered, updating");
                tex.stages = stages;
                tex.name = name;
                return;
            }
        }

        TextureBinding texBinding{};
        texBinding.binding = binding;
        texBinding.stages = stages;
        texBinding.name = name.empty() ? "Texture_" + std::to_string(binding) : name;

        obj->textureBindings.push_back(texBinding);

        CE_LOG_DEBUG("Registered texture binding for object " << id << ": binding=" << binding << " name=" << texBinding.name);
    }

    void VulkanRenderer::finalizeRenderObject(size_t id)
    {
        auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("finalizeRenderObject: Invalid render object ID: " << id);
            return;
        }

        // Use custom descriptor set layout if we have registered bindings, otherwise use default (empty)
        const vk::DescriptorSetLayout* layoutToUse = nullptr;
        bool usesCustomLayout = false;

        // Check if custom layout exists (it's created in loadShader when bindings are registered)
        if (!obj->uboBindings.empty() || !obj->textureBindings.empty())
        {
            layoutToUse = &*obj->customDescriptorSetLayout;
            usesCustomLayout = true;
        }
        else
        {
            layoutToUse = &*_ctx._descriptorSetLayout;
            usesCustomLayout = false;
        }

        // Create descriptor pool 
        std::vector<vk::DescriptorPoolSize> poolSizes;
        uint32_t uboCount = static_cast<uint32_t>(obj->uboBindings.size());
        if (uboCount > 0)
        {
            poolSizes.emplace_back(vk::DescriptorType::eUniformBuffer, uboCount * MAX_FRAMES_IN_FLIGHT);
        }

        // Include combined image sampler for each registered texture binding
        uint32_t textureCount = static_cast<uint32_t>(obj->textureBindings.size());
        if (textureCount > 0)
        {
            poolSizes.emplace_back(vk::DescriptorType::eCombinedImageSampler, textureCount * MAX_FRAMES_IN_FLIGHT);
        }

        if (poolSizes.empty())
        {
            poolSizes.emplace_back(vk::DescriptorType::eUniformBuffer, MAX_FRAMES_IN_FLIGHT);
        }

        vk::DescriptorPoolCreateInfo poolInfo{};
        poolInfo.flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet;
        poolInfo.maxSets = MAX_FRAMES_IN_FLIGHT;
        poolInfo.poolSizeCount = static_cast<uint32_t>(poolSizes.size());
        poolInfo.pPoolSizes = poolSizes.data();
        obj->descriptorPool = vk::raii::DescriptorPool(_ctx._device, poolInfo);

        // Create descriptor sets
        std::vector<vk::DescriptorSetLayout> layouts(MAX_FRAMES_IN_FLIGHT, *layoutToUse);
        vk::DescriptorSetAllocateInfo allocInfo{};
        allocInfo.descriptorPool = obj->descriptorPool;
        allocInfo.descriptorSetCount = static_cast<uint32_t>(layouts.size());
        allocInfo.pSetLayouts = layouts.data();

        obj->descriptorSets.clear();
        obj->descriptorSets = _ctx._device.allocateDescriptorSets(allocInfo);

        // Validate that buffers are created for all registered UBOs
        if (obj->dynamicUniformBuffers.size() != obj->uboBindings.size())
        {
            CE_LOG_ERROR("finalizeRenderObject: Mismatch between UBO bindings (" << obj->uboBindings.size()
                << ") and dynamic uniform buffers (" << obj->dynamicUniformBuffers.size()
                << ") for object " << id << ". Ensure registerUBO() is called before finalizeRenderObject().");
            return;
        }

        // Update descriptor sets
        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
        {
            std::vector<vk::DescriptorBufferInfo> bufferInfos;
            std::vector<vk::DescriptorImageInfo> imageInfos;
            std::vector<vk::WriteDescriptorSet> descriptorWrites;

            for (size_t uboIdx = 0; uboIdx < obj->uboBindings.size(); uboIdx++)
            {
                const auto& ubo = obj->uboBindings[uboIdx];

                if (uboIdx >= obj->dynamicUniformBuffers.size())
                {
                    CE_LOG_ERROR("finalizeRenderObject: UBO binding index " << uboIdx
                        << " exceeds dynamicUniformBuffers size for object " << id);
                    return;
                }

                if (i >= obj->dynamicUniformBuffers[uboIdx].size())
                {
                    CE_LOG_ERROR("finalizeRenderObject: Frame index " << i
                        << " exceeds buffer vector size for UBO binding " << uboIdx
                        << " for object " << id);
                    return;
                }

                VkBuffer bufferHandle = obj->dynamicUniformBuffers[uboIdx][i].buffer();

                if (bufferHandle == VK_NULL_HANDLE)
                {
                    CE_LOG_ERROR("finalizeRenderObject: Buffer is VK_NULL_HANDLE for UBO binding "
                        << ubo.binding << " frame " << i << " for object " << id
                        << ". Ensure registerUBO() was called successfully and buffers were created.");
                    return;
                }

                vk::DescriptorBufferInfo bufferInfo{};
                bufferInfo.buffer = static_cast<vk::Buffer>(bufferHandle);
                bufferInfo.offset = 0;
                bufferInfo.range = static_cast<vk::DeviceSize>(ubo.size);
                bufferInfos.push_back(bufferInfo);
            }

            // Build image infos for registered texture bindings (in binding order)
            // Map binding -> imageInfo index for correct descriptor writes
            std::unordered_map<uint32_t, size_t> bindingToImageIdx;

            for (const auto& tex : obj->textureBindings)
            {
                // Find texture for this binding
                auto texIt = obj->textures.find(tex.binding);
                if (texIt != obj->textures.end() && texIt->second.image.image() != VK_NULL_HANDLE)
                {
                    vk::DescriptorImageInfo imageInfo{};
                    imageInfo.sampler = *texIt->second.sampler;
                    imageInfo.imageView = *texIt->second.imageView;
                    imageInfo.imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
                    bindingToImageIdx[tex.binding] = imageInfos.size();
                    imageInfos.push_back(imageInfo);
                }
                else
                {
                    CE_LOG_WARN("finalizeRenderObject: No texture found for binding " << tex.binding
                        << " on object " << id << ". Texture binding is registered but texture was not created.");
                }
            }

            for (size_t uboIdx = 0; uboIdx < obj->uboBindings.size(); uboIdx++)
            {
                const auto& ubo = obj->uboBindings[uboIdx];

                vk::WriteDescriptorSet uboWrite{};
                uboWrite.dstSet = obj->descriptorSets[i];
                uboWrite.dstBinding = ubo.binding;
                uboWrite.dstArrayElement = 0;
                uboWrite.descriptorCount = 1;
                uboWrite.descriptorType = vk::DescriptorType::eUniformBuffer;
                uboWrite.pBufferInfo = &bufferInfos[uboIdx];
                descriptorWrites.push_back(uboWrite);
            }

            // Add texture descriptor writes (use bindingToImageIdx to find correct imageInfo)
            for (const auto& tex : obj->textureBindings)
            {
                auto imgIdxIt = bindingToImageIdx.find(tex.binding);
                if (imgIdxIt != bindingToImageIdx.end() && imgIdxIt->second < imageInfos.size())
                {
                    vk::WriteDescriptorSet samplerWrite{};
                    samplerWrite.dstSet = obj->descriptorSets[i];
                    samplerWrite.dstBinding = tex.binding;
                    samplerWrite.dstArrayElement = 0;
                    samplerWrite.descriptorCount = 1;
                    samplerWrite.descriptorType = vk::DescriptorType::eCombinedImageSampler;
                    samplerWrite.pImageInfo = &imageInfos[imgIdxIt->second];
                    descriptorWrites.push_back(samplerWrite);
                }
            }

            if (!descriptorWrites.empty())
            {
                _ctx._device.updateDescriptorSets(descriptorWrites, {});
            }
        }

        CE_LOG_DEBUG("Finalized render object: " << id);
    }

    void VulkanRenderer::setModelMatrix(size_t id, const glm::mat4& model)
    {
        auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("setModelMatrix: Invalid render object ID: " << id);
            return;
        }
        obj->modelMatrix = model;
    }

    void VulkanRenderer::setViewMatrix(size_t id, const glm::mat4& view)
    {
        auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("setViewMatrix: Invalid render object ID: " << id);
            return;
        }
        obj->viewMatrix = view;
    }

    void VulkanRenderer::setProjectionMatrix(size_t id, const glm::mat4& proj)
    {
        auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("setProjectionMatrix: Invalid render object ID: " << id);
            return;
        }

        auto projection = proj;
        projection[1][1] *= -1;
        obj->projMatrix = projection;
    }

    glm::mat4 VulkanRenderer::getModelMatrix(size_t id) const
    {
        const auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("getModelMatrix: Invalid render object ID: " << id);
            return glm::mat4(1.0f);
        }
        return obj->modelMatrix;
    }

    glm::mat4 VulkanRenderer::getViewMatrix(size_t id) const
    {
        const auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("getViewMatrix: Invalid render object ID: " << id);
            return glm::mat4(1.0f);
        }
        return obj->viewMatrix;
    }

    glm::mat4 VulkanRenderer::getProjectionMatrix(size_t id) const
    {
        const auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("getProjectionMatrix: Invalid render object ID: " << id);
            return glm::mat4(1.0f);
        }
        return obj->projMatrix;
    }

    void VulkanRenderer::setMatrices(size_t id, const glm::mat4& model, const glm::mat4& view, const glm::mat4& proj)
    {
        auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("setMatrices: Invalid render object ID: " << id);
            return;
        }
        obj->modelMatrix = model;
        obj->viewMatrix = view;

        auto projection = proj;
        projection[1][1] *= -1;
        obj->projMatrix = projection;
    }

    float VulkanRenderer::getAspectRatio() const
    {
        return static_cast<float>(_ctx._swapChainExtent.width) /
            static_cast<float>(_ctx._swapChainExtent.height);
    }

    void VulkanRenderer::setClearColor(float r, float g, float b, float a)
    {
        _ctx._clearColor = { r, g, b, a };
    }

    void VulkanRenderer::createCommandBuffers()
    {
        _ceCommandPool.createCommandBuffer();
    }

    void VulkanRenderer::recreateSwapChain()
    {
        int width = 0, height = 0;
        _window->getWindowSizeInPixels(&width, &height);
        while (width == 0 || height == 0)
        {
            _window->getWindowSizeInPixels(&width, &height);
            _window->waitEvents();
        }

        _ceSwapChain.recreateSwapChain(width, height);
        createColorResources();
        createDepthResources();
    }

    void VulkanRenderer::createTexture(size_t id, uint32_t binding, const std::string& texturePath, const createTextureOptions& options)
    {
        auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("createTexture: Invalid render object ID: " << id);
            return;
        }

        // Check if binding is registered
        bool bindingRegistered = false;
        for (const auto& tex : obj->textureBindings)
        {
            if (tex.binding == binding)
            {
                bindingRegistered = true;
                break;
            }
        }

        if (!bindingRegistered)
        {
            CE_LOG_ERROR("createTexture: Texture binding " << binding << " not registered for object " << id << ". Call registerTexture() first.");
            return;
        }

        obj->textures.erase(binding);

        fs::path path{ (ce::platform::FileSystem::GetInstance().GetTexturesDirectory() / fs::path(texturePath)).make_preferred() };
        std::string normalizedPath = path.string();

        // Load texture using SDL
        SDL_Surface* surface = IMG_Load(normalizedPath.c_str());
        if (!surface)
        {
            CE_LOG_ERROR("createTexture: Failed to load texture: " << texturePath);
            return;
        }

        SDL_Surface* rgbaSurface = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
        SDL_DestroySurface(surface);

        if (!rgbaSurface)
        {
            CE_LOG_ERROR("createTexture: Failed to convert texture format: " << texturePath);
            return;
        }

        int texWidth = rgbaSurface->w;
        int texHeight = rgbaSurface->h;
        vk::DeviceSize imageSize = texWidth * texHeight * 4;

        uint32_t mipLevels = options.genMipmap ? static_cast<uint32_t>(std::floor(std::log2(std::max(texWidth, texHeight)))) + 1 : 1;

        VulkanAllocator::BufferAllocation stagingBuffer = _ctx._memAllocator.createBuffer(
            imageSize, vk::BufferUsageFlagBits::eTransferSrc, VMA_MEMORY_USAGE_AUTO,
            VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
            "render-object-texture-staging");

        _ctx._memAllocator.upload(stagingBuffer, rgbaSurface->pixels, imageSize);
        SDL_DestroySurface(rgbaSurface);

        vk::Format textureFormat = vk::Format::eR8G8B8A8Srgb;

        // Create texture resources
        TextureResources& texRes = obj->textures[binding];

        texRes.image = _ctx._memAllocator.createImage(
            static_cast<uint32_t>(texWidth), static_cast<uint32_t>(texHeight), mipLevels,
            vk::SampleCountFlagBits::e1, textureFormat, vk::ImageTiling::eOptimal,
            vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled,
            VMA_MEMORY_USAGE_AUTO, VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT, "render-object-texture-" + std::to_string(binding));

        texRes.format = textureFormat;
        texRes.mipLevels = mipLevels;
        texRes.path = normalizedPath;

        // Transition image layout for transfer
        vk::CommandBufferAllocateInfo cmdAllocInfo{};
        cmdAllocInfo.commandPool = _ctx._commandPool;
        cmdAllocInfo.level = vk::CommandBufferLevel::ePrimary;
        cmdAllocInfo.commandBufferCount = 1;

        vk::raii::CommandBuffer cmdBuffer = std::move(_ctx._device.allocateCommandBuffers(cmdAllocInfo).front());

        cmdBuffer.begin({ vk::CommandBufferUsageFlagBits::eOneTimeSubmit });

        vk::ImageMemoryBarrier barrier{};
        barrier.oldLayout = vk::ImageLayout::eUndefined;
        barrier.newLayout = vk::ImageLayout::eTransferDstOptimal;
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.image = texRes.image.image();
        barrier.subresourceRange = { vk::ImageAspectFlagBits::eColor, 0, mipLevels, 0, 1 };
        barrier.srcAccessMask = {};
        barrier.dstAccessMask = vk::AccessFlagBits::eTransferWrite;

        cmdBuffer.pipelineBarrier(vk::PipelineStageFlagBits::eTopOfPipe, vk::PipelineStageFlagBits::eTransfer, {}, {}, {}, barrier);

        // Copy buffer to image
        vk::BufferImageCopy region{};
        region.bufferOffset = 0;
        region.bufferRowLength = 0;
        region.bufferImageHeight = 0;
        region.imageSubresource = { vk::ImageAspectFlagBits::eColor, 0, 0, 1 };
        region.imageOffset = vk::Offset3D(0, 0, 0);
        region.imageExtent = vk::Extent3D(static_cast<uint32_t>(texWidth), static_cast<uint32_t>(texHeight), 1);

        cmdBuffer.copyBufferToImage(stagingBuffer.buffer(), texRes.image.image(), vk::ImageLayout::eTransferDstOptimal, { region });

        // Transition to shader read layout or generate mipmaps
        if (options.genMipmap)
        {
            // Generate mipmaps
            barrier.oldLayout = vk::ImageLayout::eTransferDstOptimal;
            barrier.newLayout = vk::ImageLayout::eTransferSrcOptimal;
            barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
            barrier.dstAccessMask = vk::AccessFlagBits::eTransferRead;

            int32_t mipWidth = texWidth;
            int32_t mipHeight = texHeight;

            for (uint32_t i = 1; i < mipLevels; i++)
            {
                barrier.subresourceRange.baseMipLevel = i - 1;
                cmdBuffer.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eTransfer, {}, {}, {}, barrier);

                vk::ImageBlit blit{};
                blit.srcOffsets[0] = vk::Offset3D(0, 0, 0);
                blit.srcOffsets[1] = vk::Offset3D(mipWidth, mipHeight, 1);
                blit.srcSubresource = { vk::ImageAspectFlagBits::eColor, i - 1, 0, 1 };
                blit.dstOffsets[0] = vk::Offset3D(0, 0, 0);
                blit.dstOffsets[1] = vk::Offset3D(mipWidth > 1 ? mipWidth / 2 : 1, mipHeight > 1 ? mipHeight / 2 : 1, 1);
                blit.dstSubresource = { vk::ImageAspectFlagBits::eColor, i, 0, 1 };

                cmdBuffer.blitImage(texRes.image.image(), vk::ImageLayout::eTransferSrcOptimal, texRes.image.image(), vk::ImageLayout::eTransferDstOptimal, { blit }, vk::Filter::eLinear);

                barrier.oldLayout = vk::ImageLayout::eTransferSrcOptimal;
                barrier.newLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
                barrier.srcAccessMask = vk::AccessFlagBits::eTransferRead;
                barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

                cmdBuffer.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eFragmentShader, {}, {}, {}, barrier);

                if (mipWidth > 1) mipWidth /= 2;
                if (mipHeight > 1) mipHeight /= 2;
            }

            barrier.subresourceRange.baseMipLevel = mipLevels - 1;
            barrier.oldLayout = vk::ImageLayout::eTransferDstOptimal;
            barrier.newLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
            barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
            barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

            cmdBuffer.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eFragmentShader, {}, {}, {}, barrier);
        }
        else
        {
            barrier.oldLayout = vk::ImageLayout::eTransferDstOptimal;
            barrier.newLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
            barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
            barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

            cmdBuffer.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eFragmentShader, {}, {}, {}, barrier);
        }

        cmdBuffer.end();

        vk::SubmitInfo submitInfo{};
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &*cmdBuffer;
        _ctx._graphicsQueue.submit(submitInfo, nullptr);
        _ctx._graphicsQueue.waitIdle();

        // No manual vmaDestroyBuffer — stagingBuffer cleans itself up when it goes out of scope.

        // Create image view
        texRes.imageView = _ceBuffer.createImageView(texRes.image.image(), textureFormat, vk::ImageAspectFlagBits::eColor, mipLevels);

        // Create sampler
        vk::PhysicalDeviceProperties properties = _ctx._physicalDevice.getProperties();

        vk::Filter vkFilter = (options.filter == Filter::NEAREST) ? vk::Filter::eNearest : vk::Filter::eLinear;
        vk::SamplerMipmapMode vkMipmapMode = (options.mipmapFilter == Filter::NEAREST) ? vk::SamplerMipmapMode::eNearest : vk::SamplerMipmapMode::eLinear;

        vk::SamplerAddressMode vkWrapMode{};
        switch (options.wrap)
        {
            case WrapMode::REPEAT:          vkWrapMode = vk::SamplerAddressMode::eRepeat;         break;
            case WrapMode::MIRRORED_REPEAT: vkWrapMode = vk::SamplerAddressMode::eMirroredRepeat; break;
            case WrapMode::CLAMP_TO_EDGE:   vkWrapMode = vk::SamplerAddressMode::eClampToEdge;    break;
            case WrapMode::CLAMP_TO_BORDER: vkWrapMode = vk::SamplerAddressMode::eClampToBorder;  break;
        }

        vk::SamplerCreateInfo samplerInfo{};
        samplerInfo.magFilter = vkFilter;
        samplerInfo.minFilter = vkFilter;
        samplerInfo.mipmapMode = vkMipmapMode;
        samplerInfo.addressModeU = vkWrapMode;
        samplerInfo.addressModeV = vkWrapMode;
        samplerInfo.addressModeW = vkWrapMode;
        samplerInfo.mipLodBias = 0.0f;
        samplerInfo.anisotropyEnable = vk::True;
        samplerInfo.maxAnisotropy = properties.limits.maxSamplerAnisotropy;
        samplerInfo.compareEnable = vk::False;
        samplerInfo.compareOp = vk::CompareOp::eAlways;
        samplerInfo.minLod = 0.0f;
        samplerInfo.maxLod = static_cast<float>(mipLevels);

        texRes.sampler = vk::raii::Sampler(_ctx._device, samplerInfo);

        CE_LOG_DEBUG("Created texture for binding " << binding << ": " << texturePath);
    }

    void VulkanRenderer::createTextureKTX(size_t id, uint32_t binding, const std::string& texturePath, const createTextureOptions& options)
    {
        auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("createTextureKTX: Invalid render object ID: " << id);
            return;
        }

        // Check if binding is registered
        bool bindingRegistered = false;
        for (const auto& tex : obj->textureBindings)
        {
            if (tex.binding == binding)
            {
                bindingRegistered = true;
                break;
            }
        }

        if (!bindingRegistered)
        {
            CE_LOG_ERROR("createTextureKTX: Texture binding " << binding << " not registered for object " << id << ". Call registerTexture() first.");
            return;
        }

        obj->textures.erase(binding);

        fs::path path{ (ce::platform::FileSystem::GetInstance().GetTexturesDirectory() / fs::path(texturePath)).make_preferred() };
        std::string normalizedPath = path.string();

        // Load KTX texture
        ktxTexture* kTexture;
        KTX_error_code result = ktxTexture_CreateFromNamedFile(
            normalizedPath.c_str(),
            KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT,
            &kTexture);

        if (result != KTX_SUCCESS)
        {
            CE_LOG_ERROR("createTextureKTX: Failed to load KTX texture: " << texturePath << " (KTX error: " << result << ")");
            return;
        }

        // Determine format
        vk::Format textureFormat;
        bool needsRGBtoRGBAConversion = false;
        bool hasPreGeneratedMips = false;
        uint32_t texWidth = 0;
        uint32_t texHeight = 0;
        uint32_t mipLevels = 1;
        const unsigned char* ktxTextureData = nullptr;
        ktx_size_t ktxImageSize = 0;

        if (kTexture->classId == ktxTexture2_c)
        {
            auto* ktx2 = reinterpret_cast<ktxTexture2*>(kTexture);
            textureFormat = static_cast<vk::Format>(ktx2->vkFormat);
            texWidth = ktx2->baseWidth;
            texHeight = ktx2->baseHeight;
            hasPreGeneratedMips = ktx2->numLevels > 1;
            mipLevels = hasPreGeneratedMips ? ktx2->numLevels : (options.genMipmap ? static_cast<uint32_t>(std::floor(std::log2(std::max(texWidth, texHeight)))) + 1 : 1);
            ktxTextureData = ktxTexture_GetData(kTexture);
            ktxImageSize = ktxTexture_GetDataSize(kTexture);

            // Handle RGB to RGBA conversion
            switch (textureFormat)
            {
                case vk::Format::eR8G8B8Srgb:
                    textureFormat = vk::Format::eR8G8B8A8Srgb;
                    needsRGBtoRGBAConversion = true;
                    break;
                case vk::Format::eR8G8B8Unorm:
                    textureFormat = vk::Format::eR8G8B8A8Unorm;
                    needsRGBtoRGBAConversion = true;
                    break;
                case vk::Format::eB8G8R8Srgb:
                    textureFormat = vk::Format::eB8G8R8A8Srgb;
                    needsRGBtoRGBAConversion = true;
                    break;
                case vk::Format::eB8G8R8Unorm:
                    textureFormat = vk::Format::eB8G8R8A8Unorm;
                    needsRGBtoRGBAConversion = true;
                    break;
                case vk::Format::eUndefined:
                    textureFormat = vk::Format::eR8G8B8A8Unorm;
                    break;
            }
        }
        else
        {
            auto* ktx1 = reinterpret_cast<ktxTexture1*>(kTexture);
            texWidth = ktx1->baseWidth;
            texHeight = ktx1->baseHeight;
            hasPreGeneratedMips = ktx1->numLevels > 1;
            mipLevels = hasPreGeneratedMips ? ktx1->numLevels : (options.genMipmap ? static_cast<uint32_t>(std::floor(std::log2(std::max(texWidth, texHeight)))) + 1 : 1);
            ktxTextureData = ktxTexture_GetData(kTexture);
            ktxImageSize = ktxTexture_GetDataSize(kTexture);

            switch (ktx1->glInternalformat)
            {
                case 0x1907: // GL_RGB
                    textureFormat = vk::Format::eR8G8B8A8Unorm;
                    needsRGBtoRGBAConversion = true;
                    break;
                case 0x8C40: // GL_SRGB
                case 0x8C41: // GL_SRGB8
                    textureFormat = vk::Format::eR8G8B8A8Srgb;
                    needsRGBtoRGBAConversion = true;
                    break;
                case 0x80E0: // GL_BGR
                    textureFormat = vk::Format::eB8G8R8A8Unorm;
                    needsRGBtoRGBAConversion = true;
                    break;
                case 0x1908: // GL_RGBA
                    textureFormat = vk::Format::eR8G8B8A8Unorm;
                    break;
                default:
                    textureFormat = vk::Format::eR8G8B8A8Unorm;
                    break;
            }
        }

        // Create staging buffer
        VulkanAllocator::BufferAllocation stagingBuffer;

        if (needsRGBtoRGBAConversion)
        {
            ktx_size_t totalRGBASize = 0;
            if (hasPreGeneratedMips)
            {
                for (uint32_t mipLevel = 0; mipLevel < mipLevels; mipLevel++)
                {
                    uint32_t mipWidth = std::max(1u, texWidth >> mipLevel);
                    uint32_t mipHeight = std::max(1u, texHeight >> mipLevel);
                    totalRGBASize += static_cast<ktx_size_t>(mipWidth) * static_cast<ktx_size_t>(mipHeight) * 4;
                }
            }
            else
            {
                totalRGBASize = static_cast<ktx_size_t>(texWidth) * static_cast<ktx_size_t>(texHeight) * 4;
            }

            stagingBuffer = _ctx._memAllocator.createBuffer(
                totalRGBASize, vk::BufferUsageFlagBits::eTransferSrc, VMA_MEMORY_USAGE_AUTO,
                VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
                "render-object-texture-ktx-staging");


            void* data = _ctx._memAllocator.map(stagingBuffer);
            unsigned char* rgbaData = static_cast<unsigned char*>(data);

            if (hasPreGeneratedMips)
            {
                ktx_size_t rgbaOffset = 0;
                for (uint32_t mipLevel = 0; mipLevel < mipLevels; mipLevel++)
                {
                    uint32_t mipWidth = std::max(1u, texWidth >> mipLevel);
                    uint32_t mipHeight = std::max(1u, texHeight >> mipLevel);

                    ktx_size_t rgbOffset;
                    ktxTexture_GetImageOffset(kTexture, mipLevel, 0, 0, &rgbOffset);
                    const unsigned char* rgbMipData = ktxTextureData + rgbOffset;

                    for (size_t i = 0; i < mipWidth * mipHeight; i++)
                    {
                        rgbaData[rgbaOffset + i * 4 + 0] = rgbMipData[i * 3 + 0];
                        rgbaData[rgbaOffset + i * 4 + 1] = rgbMipData[i * 3 + 1];
                        rgbaData[rgbaOffset + i * 4 + 2] = rgbMipData[i * 3 + 2];
                        rgbaData[rgbaOffset + i * 4 + 3] = 255;
                    }

                    rgbaOffset += static_cast<ktx_size_t>(mipWidth) * static_cast<ktx_size_t>(mipHeight) * 4;
                }
            }
            else
            {
                for (size_t i = 0; i < texWidth * texHeight; i++)
                {
                    rgbaData[i * 4 + 0] = ktxTextureData[i * 3 + 0];
                    rgbaData[i * 4 + 1] = ktxTextureData[i * 3 + 1];
                    rgbaData[i * 4 + 2] = ktxTextureData[i * 3 + 2];
                    rgbaData[i * 4 + 3] = 255;
                }
            }

            _ctx._memAllocator.unmap(stagingBuffer);
        }
        else
        {
            ktx_size_t bufferSize = hasPreGeneratedMips ? 0 : ktxImageSize;
            if (hasPreGeneratedMips)
            {
                for (uint32_t i = 0; i < mipLevels; i++)
                {
                    bufferSize += ktxTexture_GetImageSize(kTexture, i);
                }
            }

            stagingBuffer = _ctx._memAllocator.createBuffer(
                bufferSize, vk::BufferUsageFlagBits::eTransferSrc, VMA_MEMORY_USAGE_AUTO,
                VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
                "render-object-texture-ktx-staging");

            _ctx._memAllocator.upload(stagingBuffer, ktxTextureData, bufferSize);
        }

        // Create texture resources
        TextureResources& texRes = obj->textures[binding];

        texRes.image = _ctx._memAllocator.createImage(
            texWidth, texHeight, mipLevels,
            vk::SampleCountFlagBits::e1, textureFormat, vk::ImageTiling::eOptimal,
            vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled,
            VMA_MEMORY_USAGE_AUTO, VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT, "render-object-texture-ktx-" + std::to_string(binding));

        texRes.format = textureFormat;
        texRes.mipLevels = mipLevels;
        texRes.path = normalizedPath;

        // Create command buffer for transfers
        vk::CommandBufferAllocateInfo cmdAllocInfo{};
        cmdAllocInfo.commandPool = _ctx._commandPool;
        cmdAllocInfo.level = vk::CommandBufferLevel::ePrimary;
        cmdAllocInfo.commandBufferCount = 1;

        vk::raii::CommandBuffer cmdBuffer = std::move(_ctx._device.allocateCommandBuffers(cmdAllocInfo).front());

        cmdBuffer.begin({ vk::CommandBufferUsageFlagBits::eOneTimeSubmit });

        // Transition to transfer dst
        vk::ImageMemoryBarrier barrier{};
        barrier.oldLayout = vk::ImageLayout::eUndefined;
        barrier.newLayout = vk::ImageLayout::eTransferDstOptimal;
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.image = texRes.image.image();
        barrier.subresourceRange = { vk::ImageAspectFlagBits::eColor, 0, mipLevels, 0, 1 };
        barrier.srcAccessMask = {};
        barrier.dstAccessMask = vk::AccessFlagBits::eTransferWrite;

        cmdBuffer.pipelineBarrier(vk::PipelineStageFlagBits::eTopOfPipe, vk::PipelineStageFlagBits::eTransfer, {}, {}, {}, barrier);

        // Copy buffer to image
        if (hasPreGeneratedMips)
        {
            ktx_size_t offset = 0;
            for (uint32_t mipLevel = 0; mipLevel < mipLevels; mipLevel++)
            {
                if (!needsRGBtoRGBAConversion)
                    ktxTexture_GetImageOffset(kTexture, mipLevel, 0, 0, &offset);

                uint32_t mipWidth = std::max(1u, texWidth >> mipLevel);
                uint32_t mipHeight = std::max(1u, texHeight >> mipLevel);

                vk::BufferImageCopy region{};
                region.bufferOffset = offset;
                region.bufferRowLength = 0;
                region.bufferImageHeight = 0;
                region.imageSubresource = { vk::ImageAspectFlagBits::eColor, mipLevel, 0, 1 };
                region.imageOffset = vk::Offset3D(0, 0, 0);
                region.imageExtent = vk::Extent3D(mipWidth, mipHeight, 1);

                cmdBuffer.copyBufferToImage(stagingBuffer.buffer(), texRes.image.image(), vk::ImageLayout::eTransferDstOptimal, { region });

                if (needsRGBtoRGBAConversion)
                {
                    offset += static_cast<ktx_size_t>(mipWidth) * static_cast<ktx_size_t>(mipHeight) * 4;
                }
            }

            // Transition all mips to shader read
            barrier.oldLayout = vk::ImageLayout::eTransferDstOptimal;
            barrier.newLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
            barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
            barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

            cmdBuffer.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eFragmentShader, {}, {}, {}, barrier);
        }
        else
        {
            vk::BufferImageCopy region{};
            region.bufferOffset = 0;
            region.bufferRowLength = 0;
            region.bufferImageHeight = 0;
            region.imageSubresource = { vk::ImageAspectFlagBits::eColor, 0, 0, 1 };
            region.imageOffset = vk::Offset3D(0, 0, 0);
            region.imageExtent = vk::Extent3D(texWidth, texHeight, 1);

            cmdBuffer.copyBufferToImage(stagingBuffer.buffer(), texRes.image.image(), vk::ImageLayout::eTransferDstOptimal, { region });

            if (options.genMipmap)
            {
                // Generate mipmaps
                barrier.oldLayout = vk::ImageLayout::eTransferDstOptimal;
                barrier.newLayout = vk::ImageLayout::eTransferSrcOptimal;
                barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
                barrier.dstAccessMask = vk::AccessFlagBits::eTransferRead;

                int32_t mipWidth = texWidth;
                int32_t mipHeight = texHeight;

                for (uint32_t i = 1; i < mipLevels; i++)
                {
                    barrier.subresourceRange.baseMipLevel = i - 1;
                    cmdBuffer.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eTransfer, {}, {}, {}, barrier);

                    vk::ImageBlit blit{};
                    blit.srcOffsets[0] = vk::Offset3D(0, 0, 0);
                    blit.srcOffsets[1] = vk::Offset3D(mipWidth, mipHeight, 1);
                    blit.srcSubresource = { vk::ImageAspectFlagBits::eColor, i - 1, 0, 1 };
                    blit.dstOffsets[0] = vk::Offset3D(0, 0, 0);
                    blit.dstOffsets[1] = vk::Offset3D(mipWidth > 1 ? mipWidth / 2 : 1, mipHeight > 1 ? mipHeight / 2 : 1, 1);
                    blit.dstSubresource = { vk::ImageAspectFlagBits::eColor, i, 0, 1 };

                    cmdBuffer.blitImage(texRes.image.image(), vk::ImageLayout::eTransferSrcOptimal, texRes.image.image(), vk::ImageLayout::eTransferDstOptimal, { blit }, vk::Filter::eLinear);

                    barrier.oldLayout = vk::ImageLayout::eTransferSrcOptimal;
                    barrier.newLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
                    barrier.srcAccessMask = vk::AccessFlagBits::eTransferRead;
                    barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

                    cmdBuffer.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eFragmentShader, {}, {}, {}, barrier);

                    if (mipWidth > 1) mipWidth /= 2;
                    if (mipHeight > 1) mipHeight /= 2;
                }

                barrier.subresourceRange.baseMipLevel = mipLevels - 1;
                barrier.oldLayout = vk::ImageLayout::eTransferDstOptimal;
                barrier.newLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
                barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
                barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

                cmdBuffer.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eFragmentShader, {}, {}, {}, barrier);
            }
            else
            {
                barrier.oldLayout = vk::ImageLayout::eTransferDstOptimal;
                barrier.newLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
                barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
                barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

                cmdBuffer.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eFragmentShader, {}, {}, {}, barrier);
            }
        }

        cmdBuffer.end();

        vk::SubmitInfo submitInfo{};
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &*cmdBuffer;
        _ctx._graphicsQueue.submit(submitInfo, nullptr);
        _ctx._graphicsQueue.waitIdle();

        // No manual vmaDestroyBuffer — stagingBuffer cleans itself up when it goes out of scope.
        ktxTexture_Destroy(kTexture);

        // Create image view
        texRes.imageView = _ceBuffer.createImageView(texRes.image.image(), textureFormat, vk::ImageAspectFlagBits::eColor, mipLevels);

        // Create sampler
        vk::PhysicalDeviceProperties properties = _ctx._physicalDevice.getProperties();

        vk::Filter vkFilter = (options.filter == Filter::NEAREST) ? vk::Filter::eNearest : vk::Filter::eLinear;
        vk::SamplerMipmapMode vkMipmapMode = (options.mipmapFilter == Filter::NEAREST) ? vk::SamplerMipmapMode::eNearest : vk::SamplerMipmapMode::eLinear;

        vk::SamplerAddressMode vkWrapMode{};
        switch (options.wrap)
        {
            case WrapMode::REPEAT:          vkWrapMode = vk::SamplerAddressMode::eRepeat;         break;
            case WrapMode::MIRRORED_REPEAT: vkWrapMode = vk::SamplerAddressMode::eMirroredRepeat; break;
            case WrapMode::CLAMP_TO_EDGE:   vkWrapMode = vk::SamplerAddressMode::eClampToEdge;    break;
            case WrapMode::CLAMP_TO_BORDER: vkWrapMode = vk::SamplerAddressMode::eClampToBorder;  break;
        }

        vk::SamplerCreateInfo samplerInfo{};
        samplerInfo.magFilter = vkFilter;
        samplerInfo.minFilter = vkFilter;
        samplerInfo.mipmapMode = vkMipmapMode;
        samplerInfo.addressModeU = vkWrapMode;
        samplerInfo.addressModeV = vkWrapMode;
        samplerInfo.addressModeW = vkWrapMode;
        samplerInfo.mipLodBias = 0.0f;
        samplerInfo.anisotropyEnable = vk::True;
        samplerInfo.maxAnisotropy = properties.limits.maxSamplerAnisotropy;
        samplerInfo.compareEnable = vk::False;
        samplerInfo.compareOp = vk::CompareOp::eAlways;
        samplerInfo.minLod = 0.0f;
        samplerInfo.maxLod = static_cast<float>(mipLevels);

        texRes.sampler = vk::raii::Sampler(_ctx._device, samplerInfo);

        CE_LOG_DEBUG("Created KTX texture for binding " << binding << ": " << texturePath);
    }

    void VulkanRenderer::drawFrame()
    {
        while (vk::Result::eTimeout == _ctx._device.waitForFences(*_ctx._inFlightFences[_ctx._currentFrame], vk::True, UINT64_MAX));

        auto [result, imageIndex] = _ctx._swapChain.acquireNextImage(UINT64_MAX, *_ctx._presentCompleteSemaphore[_semaphoreIndex], nullptr);

        if (result == vk::Result::eErrorOutOfDateKHR)
        {
            recreateSwapChain();
            return;
        }
        if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR)
        {
            throw std::runtime_error("failed to acquire swap chain image!");
        }

        uint32_t frameIndex = _ctx._currentFrame;

        // Check if we have render objects with their own pipelines (multi-object mode)
        bool hasMultiObjectRenderObjects = false;
        for (const auto& [id, obj] : _renderObjects)
        {
            if (!obj.descriptorSets.empty())
            {
                hasMultiObjectRenderObjects = true;
                break;
            }
        }

        _ctx._device.resetFences(*_ctx._inFlightFences[frameIndex]);
        _ctx._commandBuffers[frameIndex].reset();

        // Build draw object list
        std::vector<DrawObjectData> drawObjects;
        for (auto& [id, obj] : _renderObjects)
        {

            DrawObjectData drawData{};
            drawData.vertexBuffer = obj.vertexBuffer.buffer();
            drawData.vertexCount = obj.vertexCount;
            drawData.indexBuffer = obj.indexBuffer.buffer();
            drawData.indexCount = obj.indexCount;
            drawData.pipeline = &obj.pipeline;
            drawData.pipelineLayout = &obj.pipelineLayout;
            if (!obj.descriptorSets.empty())
            {
                drawData.descriptorSet = &obj.descriptorSets[frameIndex];
            }

            // Add push constants if configured
            if (obj.hasPushConstants && !obj.pushConstantData.empty())
            {
                drawData.pushConstantData = obj.pushConstantData.data();
                drawData.pushConstantSize = static_cast<uint32_t>(obj.pushConstantData.size());
                drawData.pushConstantStages = obj.pushConstantRange.stageFlags;
            }

            drawObjects.push_back(drawData);
        }

        _ceCommandPool.recordMultiObjectCommandBuffer(imageIndex, drawObjects);

        vk::PipelineStageFlags waitDestinationStageMask(vk::PipelineStageFlagBits::eColorAttachmentOutput);

        const vk::SubmitInfo submitInfo{
            1,
            &*_ctx._presentCompleteSemaphore[_semaphoreIndex],
            &waitDestinationStageMask,
            1,
            &*_ctx._commandBuffers[frameIndex],
            1,
            &*_ctx._renderFinishedSemaphore[imageIndex]
        };

        _ctx._graphicsQueue.submit(submitInfo, *_ctx._inFlightFences[frameIndex]);

        try
        {
            const vk::PresentInfoKHR presentInfoKHR{
                1,
                &*_ctx._renderFinishedSemaphore[imageIndex],
                1,
                &*_ctx._swapChain,
                &imageIndex
            };

            result = _ctx._graphicsQueue.presentKHR(presentInfoKHR);
            if (result == vk::Result::eErrorOutOfDateKHR || result == vk::Result::eSuboptimalKHR || _framebufferResized)
            {
                _framebufferResized = false;
                recreateSwapChain();
            }
            else if (result != vk::Result::eSuccess)
            {
                throw std::runtime_error("failed to present swap chain image!");
            }
        }
        catch (const vk::SystemError& e)
        {
            if (e.code().value() == static_cast<int>(vk::Result::eErrorOutOfDateKHR))
            {
                recreateSwapChain();
                return;
            }
            else
            {
                throw;
            }
        }

        _semaphoreIndex = (_semaphoreIndex + 1) % _ctx._presentCompleteSemaphore.size();
        _ctx._currentFrame = (frameIndex + 1) % MAX_FRAMES_IN_FLIGHT;
    }

    void VulkanRenderer::loadModelObj(size_t id, const std::string& modelPath)
    {
        auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("loadModelObj: Invalid render object ID: " << id);
            return;
        }

        fs::path path{ (ce::platform::FileSystem::GetInstance().GetModelsDirectory() / fs::path(modelPath)).make_preferred() };

        tinyobj::attrib_t attrib;
        std::vector<tinyobj::shape_t> shapes;
        std::vector<tinyobj::material_t> materials;
        std::string warn, err;
        std::vector<ce::Vertex> vertices;
        std::vector<uint32_t> indices;

        if (!LoadObj(&attrib, &shapes, &materials, &warn, &err, path.string().c_str()))
        {
            throw std::runtime_error(warn + err);
        }

        std::unordered_map<Vertex, uint32_t> uniqueVertices{};

        for (const auto& shape : shapes)
        {
            for (const auto& index : shape.mesh.indices)
            {
                Vertex vertex{};

                vertex.pos = {
                    attrib.vertices[3 * index.vertex_index + 0],
                    attrib.vertices[3 * index.vertex_index + 1],
                    attrib.vertices[3 * index.vertex_index + 2] };

                vertex.texCoord = {
                    attrib.texcoords[2 * index.texcoord_index + 0],
                    1.0f - attrib.texcoords[2 * index.texcoord_index + 1] };

                vertex.color = { 1.0f, 1.0f, 1.0f };

                if (!uniqueVertices.contains(vertex))
                {
                    uniqueVertices[vertex] = static_cast<uint32_t>(vertices.size());
                    vertices.push_back(vertex);
                }

                indices.push_back(uniqueVertices[vertex]);
            }
        }

        setVertices(id, vertices);
        setIndices(id, indices);
    }

    void VulkanRenderer::loadModelglTF(size_t id, const std::string& modelPath, bool genMipmap)
    {
        auto* obj = getRenderObject(id);
        if (!obj)
        {
            CE_LOG_ERROR("loadModelglTF: Invalid render object ID: " << id);
            return;
        }

        fs::path path{ (ce::platform::FileSystem::GetInstance().GetModelsDirectory() / fs::path(modelPath)).make_preferred() };

        tinygltf::Model model;
        tinygltf::TinyGLTF loader;
        std::string err;
        std::string warn;
        std::vector<ce::Vertex> vertices;
        std::vector<uint32_t> indices;

        loader.SetImageLoader(
            [](tinygltf::Image* image, const int image_idx, std::string* err,
                std::string* warn, int req_width, int req_height,
                const unsigned char* bytes, int size, void* user_data) -> bool
            {
                if (size >= 12)
                {
                    const unsigned char ktx2_magic[] = { 0xAB, 0x4B, 0x54, 0x58, 0x20, 0x32, 0x30, 0xBB, 0x0D, 0x0A, 0x1A, 0x0A };
                    bool isKTX2 = memcmp(bytes, ktx2_magic, 12) == 0;

                    if (isKTX2)
                    {
                        image->image.resize(size);
                        memcpy(image->image.data(), bytes, size);
                        image->width = -1;
                        image->height = -1;
                        image->component = -1;
                        image->bits = -1;
                        image->pixel_type = -1;
                        image->mimeType = "image/ktx2";
                        return true;
                    }
                }
                return tinygltf::LoadImageData(image, image_idx, err, warn, req_width, req_height, bytes, size, user_data);
            }, nullptr);

        bool ret{};

        if (path.extension() == ".glb")
        {
            ret = loader.LoadBinaryFromFile(&model, &err, &warn, path.string());
        }
        else
        {
            ret = loader.LoadASCIIFromFile(&model, &err, &warn, path.string());
        }

        if (!warn.empty())
        {
            CE_LOG_WARN("glTF warning: " << warn);
        }

        if (!err.empty())
        {
            CE_LOG_ERROR("glTF error: " << err);
        }

        if (!ret)
        {
            throw std::runtime_error("Failed to load glTF model");
        }

        for (const auto& mesh : model.meshes)
        {
            for (const auto& primitive : mesh.primitives)
            {
                const tinygltf::Accessor& indexAccessor = model.accessors[primitive.indices];
                const tinygltf::BufferView& indexBufferView = model.bufferViews[indexAccessor.bufferView];
                const tinygltf::Buffer& indexBuffer = model.buffers[indexBufferView.buffer];

                const tinygltf::Accessor& posAccessor = model.accessors[primitive.attributes.at("POSITION")];
                const tinygltf::BufferView& posBufferView = model.bufferViews[posAccessor.bufferView];
                const tinygltf::Buffer& posBuffer = model.buffers[posBufferView.buffer];

                bool hasTexCoords = primitive.attributes.find("TEXCOORD_0") != primitive.attributes.end();
                const tinygltf::Accessor* texCoordAccessor = nullptr;
                const tinygltf::BufferView* texCoordBufferView = nullptr;
                const tinygltf::Buffer* texCoordBuffer = nullptr;

                if (hasTexCoords)
                {
                    texCoordAccessor = &model.accessors[primitive.attributes.at("TEXCOORD_0")];
                    texCoordBufferView = &model.bufferViews[texCoordAccessor->bufferView];
                    texCoordBuffer = &model.buffers[texCoordBufferView->buffer];
                }

                uint32_t baseVertex = static_cast<uint32_t>(vertices.size());

                for (size_t i = 0; i < posAccessor.count; i++)
                {
                    Vertex vertex{};

                    const float* pos = reinterpret_cast<const float*>(&posBuffer.data[posBufferView.byteOffset + posAccessor.byteOffset + i * 12]);
                    vertex.pos = { pos[0], -pos[1], pos[2] };

                    if (hasTexCoords)
                    {
                        const float* texCoord = reinterpret_cast<const float*>(&texCoordBuffer->data[texCoordBufferView->byteOffset + texCoordAccessor->byteOffset + i * 8]);
                        vertex.texCoord = { texCoord[0], texCoord[1] };
                    }
                    else
                    {
                        vertex.texCoord = { 0.0f, 0.0f };
                    }

                    vertex.color = { 1.0f, 1.0f, 1.0f };

                    vertices.push_back(vertex);
                }

                const unsigned char* indexData = &indexBuffer.data[indexBufferView.byteOffset + indexAccessor.byteOffset];
                size_t indexCount = indexAccessor.count;
                size_t indexStride = 0;

                if (indexAccessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT)
                {
                    indexStride = sizeof(uint16_t);
                }
                else if (indexAccessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT)
                {
                    indexStride = sizeof(uint32_t);
                }
                else if (indexAccessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE)
                {
                    indexStride = sizeof(uint8_t);
                }
                else
                {
                    throw std::runtime_error("Unsupported index component type");
                }

                indices.reserve(indices.size() + indexCount);

                for (size_t i = 0; i < indexCount; i++)
                {
                    uint32_t index = 0;

                    if (indexAccessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT)
                    {
                        index = *reinterpret_cast<const uint16_t*>(indexData + i * indexStride);
                    }
                    else if (indexAccessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT)
                    {
                        index = *reinterpret_cast<const uint32_t*>(indexData + i * indexStride);
                    }
                    else if (indexAccessor.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE)
                    {
                        index = *reinterpret_cast<const uint8_t*>(indexData + i * indexStride);
                    }

                    indices.push_back(baseVertex + index);
                }
            }
        }

        setVertices(id, vertices);
        setIndices(id, indices);

        if (!model.images.empty())
        {
            const auto& image = model.images[0];

            if (image.mimeType == "image/ktx2" && !image.image.empty())
            {
                CE_LOG_INFO("Embedded ktx2 file");
                _ceBuffer.createTextureKTXFromMemory(image.image.data(), image.image.size(), { genMipmap, Filter::LINEAR, Filter::LINEAR, WrapMode::REPEAT });
            }
            else if (!image.uri.empty())
            {
                fs::path texturePath = path.parent_path() / image.uri;
                CE_LOG_INFO(texturePath.string());
                if (texturePath.extension() == ".ktx2" || texturePath.extension() == ".ktx")
                {
                    CE_LOG_INFO("External ktx2 file");
                    _ceBuffer.createTextureKTX(texturePath.string(), { genMipmap, Filter::LINEAR, Filter::LINEAR, WrapMode::REPEAT });
                }
                else
                {
                    CE_LOG_INFO("External png/jpg file");
                    _ceBuffer.createTexture(texturePath.string(), { genMipmap, Filter::LINEAR, Filter::LINEAR, WrapMode::REPEAT });
                }
            }
            else if (!image.image.empty() && image.width > 0)
            {
                CE_LOG_INFO("Embedded png/jpg file");
                _ceBuffer.createTextureFromMemory(image.image.data(), image.width, image.height, image.component, { genMipmap, Filter::LINEAR, Filter::LINEAR, WrapMode::REPEAT });
            }
        }
    }
}