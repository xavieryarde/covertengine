#include "test.hpp"

	Test::Test()
		: _isRunning{ false }
		, _engine{}
	{
		CE_LOG_DEBUG("Game constructor called");
	}

	Test::~Test()
	{
		CE_LOG_DEBUG("Game destructor called");
	}

	bool Test::init()
	{
		try
		{

			_engine.init("Triangle", 800, 600);

			ce::RendererConfig config{};
			config.msaaSamples = ce::MsaaSamples::X8;
			config.enableSampleShading = true;
			config.vsync = true;

			_engine.renderer().init(config);

			//initTriangle();

			//initRectangle();

			//initDepthRectangles();

			//initCube();

			//initModel();

			initMultipleObjects();

			//initPBRSpheres();

			CE_LOG_INFO("Engine initialized successfully");
		}
		catch (const std::exception& e)
		{
			CE_LOG_FATAL("Engine initialization failed: " << e.what());
			if (!SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "ERROR", e.what(), _engine.window().getWindow<SDL_Window *>() ? _engine.window().getWindow<SDL_Window*>() : nullptr))
			{
				CE_LOG_ERROR("message box failed: " << std::string(SDL_GetError()));
			}
			return false;
		}

		_isRunning = true;
		return true;
	}

	void Test::run()
	{
		while (_isRunning)
		{
			_engine.window().processEvents(_isRunning);

			if (!_isRunning)
			{
				break;
			}

			render();
		}
		cleanUp();
	}

	void Test::render()
	{
		_engine.renderer().setClearColor(0.05f, 0.05f, 0.05f, 1.0f);

		//static auto startTime = std::chrono::high_resolution_clock::now();
		//auto currentTime = std::chrono::high_resolution_clock::now();
		//float time = std::chrono::duration<float>(currentTime - startTime).count();

		//// Update light positions and colors (vec4 so UBO layout matches shader float4)
		//for (unsigned int i = 0; i < 4; ++i)
		//{
		//	glm::vec3 newPos = _lightPositions[i];
		//	_lightingData.lightPositions[i] = glm::vec4(newPos, 1.0f);
		//	_lightingData.lightColors[i] = glm::vec4(_lightColors[i], 1.0f);
		//}
		//_lightingData.cameraPosition = glm::vec4(_camPos, 1.0f);

		//// Update lighting data for every PBR sphere (each has its own UBO at binding 1)
		//for (size_t id : _sphereIds)
		//	_engine.renderer().updateUBO(id, 1, &_lightingData);
		//for (size_t id : _lightSphereIds)
		//	_engine.renderer().updateUBO(id, 1, &_lightingData);

		//// Update grid spheres - just update their UBOs and push constants
		//size_t sphereIdx = 0;
		//for (int row = 0; row < _nrRows; ++row)
		//{
		//	_material.metallic = static_cast<float>(row) / static_cast<float>(_nrRows);

		//	for (int col = 0; col < _nrColumns; ++col)
		//	{
		//		_material.roughness = glm::clamp(static_cast<float>(col) / static_cast<float>(_nrColumns), 0.05f, 1.0f);

		//		glm::mat4 model = glm::mat4(1.0f);
		//		model = glm::translate(model, glm::vec3((col - (_nrColumns / 2)) * _spacing, (row - (_nrRows / 2)) * _spacing, 0.0f));

		//		_ubo.model = model;
		//		glm::mat3 nm = glm::transpose(glm::inverse(glm::mat3(model)));
		//		_ubo.normalMatrix0 = glm::vec4(nm[0], 0.0f);
		//		_ubo.normalMatrix1 = glm::vec4(nm[1], 0.0f);
		//		_ubo.normalMatrix2 = glm::vec4(nm[2], 0.0f);

		//		size_t sphereId = _sphereIds[sphereIdx++];
		//		_engine.renderer().updateUBO(sphereId, 0, &_ubo);
		//		_engine.renderer().setPushConstants(sphereId, 0, sizeof(MaterialPushConstants), &_material);
		//	}
		//}

		//// Update light spheres
		//for (unsigned int i = 0; i < 4; ++i)
		//{
		//	glm::mat4 model = glm::mat4(1.0f);
		//	model = glm::translate(model, glm::vec3(_lightingData.lightPositions[i]));
		//	model = glm::scale(model, glm::vec3(0.5f));
		//	_ubo.model = model;
		//	glm::mat3 nm = glm::transpose(glm::inverse(glm::mat3(model)));
		//	_ubo.normalMatrix0 = glm::vec4(nm[0], 0.0f);
		//	_ubo.normalMatrix1 = glm::vec4(nm[1], 0.0f);
		//	_ubo.normalMatrix2 = glm::vec4(nm[2], 0.0f);

		//	size_t sphereId = _lightSphereIds[i];
		//	_engine.renderer().updateUBO(sphereId, 0, &_ubo);
		//	_engine.renderer().setPushConstants(sphereId, 0, sizeof(MaterialPushConstants), &_material);
		//}

		_engine.renderer().drawFrame();
	}

	void Test::cleanUp()
	{
		_engine.renderer().cleanUp();
	}

	void Test::initTriangle()
	{

		size_t triangle = _engine.renderer().createRenderObject();

		std::vector<ce::VertexColor> vertices = {
			{{0.0f, -0.5f, 0.0f}, {1.0f, 1.0f, 1.0f}},
			{{0.5f, 0.5f, 0.0f}, {0.0f, 1.0f, 0.0f}},
			{{-0.5f, 0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}}
		};

		_engine.renderer().registerUBO(triangle, 0, sizeof(ce::UniformBufferObject), ce::ShaderStageFlags::Vertex, "ModelViewProj", true);

		_engine.renderer().setVertices(triangle, vertices);
		_engine.renderer().loadShader(triangle, "shader_2.spv");

		_engine.renderer().finalizeRenderObject(triangle);

		ce::UniformBufferObject ubo{};
		ubo.model = glm::mat4(1.0f);
		ubo.view = glm::lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
		ubo.proj = glm::perspective(glm::radians(45.0f), _engine.renderer().getAspectRatio(), 0.1f, 100.0f);
		ubo.proj[1][1] *= -1;  // Y-flip for Vulkan (required - Vulkan's NDC has Y pointing down)

		_engine.renderer().updateUBO(triangle, 0, &ubo);

		_engine.renderer().createCommandBuffers();
	}

	void Test::initRectangle()
	{

		size_t rectangle = _engine.renderer().createRenderObject();

		std::vector<ce::VertexTextured> vertices = {
			{{-0.5f, -0.5f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}},
			{{0.5f, -0.5f, 0.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}},
			{{0.5f, 0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}},
			{{-0.5f, 0.5f, 0.0f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f}}
		};

		std::vector<uint32_t> indices = {
			0, 1, 2, 2, 3, 0
		};

		_engine.renderer().registerUBO(rectangle, 0, sizeof(ce::UniformBufferObject), ce::ShaderStageFlags::Vertex, "ModelViewProj", true);

		_engine.renderer().registerTexture(rectangle, 1, ce::ShaderStageFlags::Fragment, "Texture");

		_engine.renderer().setVertices(rectangle, vertices);
		_engine.renderer().loadShader(rectangle, "shader.spv");

		//_engine.renderer().createTexture("statue.png");
		_engine.renderer().createTextureKTX(rectangle, 1, "statue.ktx2");

		_engine.renderer().setIndices(rectangle, indices);

		_engine.renderer().finalizeRenderObject(rectangle);

		ce::UniformBufferObject ubo{};
		ubo.model = glm::mat4(1.0f);
		ubo.view = glm::lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
		ubo.proj = glm::perspective(glm::radians(45.0f), _engine.renderer().getAspectRatio(), 0.1f, 100.0f);
		ubo.proj[1][1] *= -1;  // Y-flip for Vulkan (required - Vulkan's NDC has Y pointing down)

		_engine.renderer().updateUBO(rectangle, 0, &ubo);

		_engine.renderer().createCommandBuffers();
	}

	void Test::initDepthRectangles()
	{
		size_t rectangle1 = _engine.renderer().createRenderObject();
		size_t rectangle2 = _engine.renderer().createRenderObject();

		std::vector<ce::VertexTextured> vertices1 = {
			{{-0.5f, -0.5f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}},
			{{0.5f, -0.5f, 0.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}},
			{{0.5f, 0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}},
			{{-0.5f, 0.5f, 0.0f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f}}
		};

		std::vector<uint32_t> indices1 = {
			0, 1, 2, 2, 3, 0
		};

		std::vector<ce::VertexTextured> vertices2 = {
			{{-0.5f, -0.5f, -0.5f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}},
			{{0.5f, -0.5f, -0.5f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}},
			{{0.5f, 0.5f, -0.5f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}},
			{{-0.5f, 0.5f, -0.5f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f}}
		};

		std::vector<uint32_t> indices2 = {
			0, 1, 2, 2, 3, 0
		};

		_engine.renderer().registerUBO(rectangle1, 0, sizeof(ce::UniformBufferObject), ce::ShaderStageFlags::Vertex, "ModelViewProj", true);
		_engine.renderer().registerTexture(rectangle1, 1, ce::ShaderStageFlags::Fragment, "Texture");
		_engine.renderer().setVertices(rectangle1, vertices1);
		_engine.renderer().setIndices(rectangle1, indices1);
		_engine.renderer().loadShader(rectangle1, "shader.spv");
		_engine.renderer().createTextureKTX(rectangle1, 1, "statue.ktx2");
		_engine.renderer().finalizeRenderObject(rectangle1);

		_engine.renderer().registerUBO(rectangle2, 0, sizeof(ce::UniformBufferObject), ce::ShaderStageFlags::Vertex, "ModelViewProj", true);
		_engine.renderer().registerTexture(rectangle2, 1, ce::ShaderStageFlags::Fragment, "Texture");
		_engine.renderer().setVertices(rectangle2, vertices2);
		_engine.renderer().setIndices(rectangle2, indices2);
		_engine.renderer().loadShader(rectangle2, "shader.spv");
		_engine.renderer().createTextureKTX(rectangle2, 1, "statue.ktx2");
		_engine.renderer().finalizeRenderObject(rectangle2);

		ce::UniformBufferObject ubo{};
		ubo.model = glm::mat4(1.0f);
		ubo.view = glm::lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
		ubo.proj = glm::perspective(glm::radians(45.0f), _engine.renderer().getAspectRatio(), 0.1f, 100.0f);
		ubo.proj[1][1] *= -1;  // Y-flip for Vulkan (required - Vulkan's NDC has Y pointing down)

		_engine.renderer().updateUBO(rectangle1, 0, &ubo);
		_engine.renderer().updateUBO(rectangle2, 0, &ubo);

		_engine.renderer().createCommandBuffers();
	}

	void Test::initCube()
	{

		_cube = _engine.renderer().createRenderObject();

		std::vector<ce::VertexTextured> vertices = {
			// ----- Front (+Z) -----
			{{-0.5f, -0.5f,  0.5f}, {1,0,0}, {0,0}},
			{{ 0.5f, -0.5f,  0.5f}, {0,1,0}, {1,0}},
			{{ 0.5f,  0.5f,  0.5f}, {0,0,1}, {1,1}},
			{{-0.5f,  0.5f,  0.5f}, {1,1,1}, {0,1}},

			// ----- Back (-Z) -----
			{{ 0.5f, -0.5f, -0.5f}, {1,0,0}, {0,0}},
			{{-0.5f, -0.5f, -0.5f}, {0,1,0}, {1,0}},
			{{-0.5f,  0.5f, -0.5f}, {0,0,1}, {1,1}},
			{{ 0.5f,  0.5f, -0.5f}, {1,1,1}, {0,1}},

			// ----- Left (-X) -----
			{{-0.5f, -0.5f, -0.5f}, {1,0,0}, {0,0}},
			{{-0.5f, -0.5f,  0.5f}, {0,1,0}, {1,0}},
			{{-0.5f,  0.5f,  0.5f}, {0,0,1}, {1,1}},
			{{-0.5f,  0.5f, -0.5f}, {1,1,1}, {0,1}},

			// ----- Right (+X) -----
			{{ 0.5f, -0.5f,  0.5f}, {1,0,0}, {0,0}},
			{{ 0.5f, -0.5f, -0.5f}, {0,1,0}, {1,0}},
			{{ 0.5f,  0.5f, -0.5f}, {0,0,1}, {1,1}},
			{{ 0.5f,  0.5f,  0.5f}, {1,1,1}, {0,1}},

			// ----- Top (+Y) -----
			{{-0.5f,  0.5f,  0.5f}, {1,0,0}, {0,0}},
			{{ 0.5f,  0.5f,  0.5f}, {0,1,0}, {1,0}},
			{{ 0.5f,  0.5f, -0.5f}, {0,0,1}, {1,1}},
			{{-0.5f,  0.5f, -0.5f}, {1,1,1}, {0,1}},

			// ----- Bottom (-Y) -----
			{{-0.5f, -0.5f, -0.5f}, {1,0,0}, {0,0}},
			{{ 0.5f, -0.5f, -0.5f}, {0,1,0}, {1,0}},
			{{ 0.5f, -0.5f,  0.5f}, {0,0,1}, {1,1}},
			{{-0.5f, -0.5f,  0.5f}, {1,1,1}, {0,1}},
		};


		std::vector<uint32_t> indices = {
			// Front
			0, 1, 2, 2, 3, 0,

			// Back
			4, 5, 6, 6, 7, 4,

			// Left
			8, 9, 10, 10, 11, 8,

			// Right
			12, 13, 14, 14, 15, 12,

			// Top
			16, 17, 18, 18, 19, 16,

			// Bottom
			20, 21, 22, 22, 23, 20
		};


		ce::UniformBufferObject ubo{};

		_engine.renderer().registerUBO(_cube, 0, sizeof(ce::UniformBufferObject), ce::ShaderStageFlags::Vertex, "ModelViewProj", true);
		_engine.renderer().registerTexture(_cube, 1, ce::ShaderStageFlags::Fragment, "Texture");


		ubo.model = glm::mat4(1.0f);

		ubo.view = glm::lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));

		ubo.proj = glm::perspective(glm::radians(45.0f), _engine.renderer().getAspectRatio(), 0.1f, 100.0f);

		_engine.renderer().setMatrices(_cube, ubo.model, ubo.view, ubo.proj);

		_engine.renderer().setVertices(_cube, vertices);
		_engine.renderer().setIndices(_cube, indices);
		_engine.renderer().loadShader(_cube, "shader.spv");

		//_engine.renderer().createTexture("statue.png");
		_engine.renderer().createTextureKTX(_cube, 1, "statue.ktx2");

		_engine.renderer().finalizeRenderObject(_cube);

		ubo.model = _engine.renderer().getModelMatrix(_cube);
		ubo.view = _engine.renderer().getViewMatrix(_cube);
		ubo.proj = _engine.renderer().getProjectionMatrix(_cube);

		_engine.renderer().updateUBO(_cube, 0, &ubo);

		_engine.renderer().createCommandBuffers();
	}

	void Test::initModel()
	{
		size_t modelId = _engine.renderer().createRenderObject();

		ce::MaterialSettings material{};
		material.cullMode = ce::CullMode::None;
		material.depthTestEnable = true;
		material.depthWriteEnable = true;
		material.frontFace = ce::FrontFace::Clockwise;

		_engine.renderer().registerUBO(modelId, 0, sizeof(ce::UniformBufferObject), ce::ShaderStageFlags::Vertex, "ModelViewProj", true);

		_engine.renderer().registerTexture(modelId, 1, ce::ShaderStageFlags::Fragment, "Texture");

		_engine.renderer().loadModelglTF(modelId, "viking_room/viking_room.glb");

		_engine.renderer().loadShader(modelId, "shader.spv", material);

		_engine.renderer().finalizeRenderObject(modelId);

		ce::UniformBufferObject ubo{};
		ubo.model = glm::mat4(1.0f);
		ubo.view = glm::lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
		ubo.proj = glm::perspective(glm::radians(45.0f), _engine.renderer().getAspectRatio(), 0.1f, 100.0f);
		ubo.proj[1][1] *= -1;  // Y-flip for Vulkan (required - Vulkan's NDC has Y pointing down)

		_engine.renderer().updateUBO(modelId, 0, &ubo);

		_engine.renderer().createCommandBuffers();
	}

	void Test::initMultipleObjects()
	{

		_modelId = _engine.renderer().createRenderObject();

		ce::MaterialSettings modelMaterial{};
		modelMaterial.cullMode = ce::CullMode::None;
		modelMaterial.frontFace = ce::FrontFace::Clockwise;
		modelMaterial.depthTestEnable = true;
		modelMaterial.depthWriteEnable = true;

		_engine.renderer().registerUBO(_modelId, 0, sizeof(ce::UniformBufferObject), ce::ShaderStageFlags::Vertex, "ModelViewProj", true);

		_engine.renderer().registerTexture(_modelId, 1, ce::ShaderStageFlags::Fragment, "Texture");

		_engine.renderer().loadModelglTF(_modelId, "viking_room/viking_room.glb");

		_engine.renderer().loadShader(_modelId, "shader.spv", modelMaterial);

		_engine.renderer().createTextureKTX(_modelId, 1, "viking_room.ktx2");

		_cubeId = _engine.renderer().createRenderObject();

		ce::MaterialSettings cubeMaterial{};
		cubeMaterial.cullMode = ce::CullMode::Back;
		cubeMaterial.frontFace = ce::FrontFace::CounterClockwise;
		cubeMaterial.depthTestEnable = true;
		cubeMaterial.depthWriteEnable = true;

		std::vector<ce::VertexColor> cubeVertices = {
			// ----- Front (+Z) -----
			{{-0.5f, -0.5f,  0.5f}, {1,0,0}},
			{{ 0.5f, -0.5f,  0.5f}, {0,1,0}},
			{{ 0.5f,  0.5f,  0.5f}, {0,0,1}},
			{{-0.5f,  0.5f,  0.5f}, {1,1,1}},

			// ----- Back (-Z) -----
			{{ 0.5f, -0.5f, -0.5f}, {1,0,0}},
			{{-0.5f, -0.5f, -0.5f}, {0,1,0}},
			{{-0.5f,  0.5f, -0.5f}, {0,0,1}},
			{{ 0.5f,  0.5f, -0.5f}, {1,1,1}},

			// ----- Left (-X) -----
			{{-0.5f, -0.5f, -0.5f}, {1,0,0}},
			{{-0.5f, -0.5f,  0.5f}, {0,1,0}},
			{{-0.5f,  0.5f,  0.5f}, {0,0,1}},
			{{-0.5f,  0.5f, -0.5f}, {1,1,1}},

			// ----- Right (+X) -----
			{{ 0.5f, -0.5f,  0.5f}, {1,0,0}},
			{{ 0.5f, -0.5f, -0.5f}, {0,1,0}},
			{{ 0.5f,  0.5f, -0.5f}, {0,0,1}},
			{{ 0.5f,  0.5f,  0.5f}, {1,1,1}},

			// ----- Top (+Y) -----
			{{-0.5f,  0.5f,  0.5f}, {1,0,0}},
			{{ 0.5f,  0.5f,  0.5f}, {0,1,0}},
			{{ 0.5f,  0.5f, -0.5f}, {0,0,1}},
			{{-0.5f,  0.5f, -0.5f}, {1,1,1}},

			// ----- Bottom (-Y) -----
			{{-0.5f, -0.5f, -0.5f}, {1,0,0}},
			{{ 0.5f, -0.5f, -0.5f}, {0,1,0}},
			{{ 0.5f, -0.5f,  0.5f}, {0,0,1}},
			{{-0.5f, -0.5f,  0.5f}, {1,1,1}},
		};

		std::vector<uint32_t> cubeIndices = {
			0, 1, 2, 2, 3, 0,       // Front
			4, 5, 6, 6, 7, 4,       // Back
			8, 9, 10, 10, 11, 8,    // Left
			12, 13, 14, 14, 15, 12, // Right
			16, 17, 18, 18, 19, 16, // Top
			20, 21, 22, 22, 23, 20  // Bottom
		};

		_engine.renderer().registerUBO(_cubeId, 0, sizeof(ce::UniformBufferObject), ce::ShaderStageFlags::Vertex, "ModelViewProj", true);

		_engine.renderer().setVertices(_cubeId, cubeVertices);
		_engine.renderer().setIndices(_cubeId, cubeIndices);

		_engine.renderer().loadShader(_cubeId, "shader_2.spv", cubeMaterial);

		_engine.renderer().finalizeRenderObject(_modelId);
		_engine.renderer().finalizeRenderObject(_cubeId);

		ce::UniformBufferObject ubo1{};
		ubo1.model = glm::mat4(1.0f);
		ubo1.model = glm::translate(ubo1.model, glm::vec3(1.0f, 0.0f, 0.0f));
		ubo1.model = glm::scale(ubo1.model, glm::vec3(0.8f, 0.8f, 0.8f));
		ubo1.view = glm::lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
		ubo1.proj = glm::perspective(glm::radians(45.0f), _engine.renderer().getAspectRatio(), 0.1f, 100.0f);
		ubo1.proj[1][1] *= -1;  // Y-flip for Vulkan (required - Vulkan's NDC has Y pointing down)

		ce::UniformBufferObject ubo2{};
		ubo2.model = glm::mat4(1.0f);
		ubo2.model = glm::translate(ubo2.model, glm::vec3(-1.5f, 0.0f, 0.0f));
		ubo2.model = glm::scale(ubo2.model, glm::vec3(0.5f, 0.5f, 0.5f));
		ubo2.view = glm::lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
		ubo2.proj = glm::perspective(glm::radians(45.0f), _engine.renderer().getAspectRatio(), 0.1f, 100.0f);
		ubo2.proj[1][1] *= -1;  // Y-flip for Vulkan (required - Vulkan's NDC has Y pointing down)

		_engine.renderer().updateUBO(_modelId, 0, &ubo1);
		_engine.renderer().updateUBO(_cubeId, 0, &ubo2);

		_engine.renderer().createCommandBuffers();

		CE_LOG_INFO("Multiple objects initialized: Model (ID: " << _modelId << "), Cube (ID: " << _cubeId << ")");
	}

	void Test::initPBRSpheres()
	{
		_material.albedo = { 0.5f, 0.0f, 0.0f };
		_material.ao = 1.0f;

		_lightPositions[0] = glm::vec3(-10.0f, 10.0f, 10.0f);
		_lightPositions[1] = glm::vec3(10.0f, 10.0f, 10.0f);
		_lightPositions[2] = glm::vec3(-10.0f, -10.0f, 10.0f);
		_lightPositions[3] = glm::vec3(10.0f, -10.0f, 10.0f);

		_lightColors[0] = glm::vec3(300.0f, 300.0f, 300.0f);
		_lightColors[1] = glm::vec3(300.0f, 300.0f, 300.0f);
		_lightColors[2] = glm::vec3(300.0f, 300.0f, 300.0f);
		_lightColors[3] = glm::vec3(300.0f, 300.0f, 300.0f);

		_nrRows = 7;
		_nrColumns = 7;
		_spacing = 2.5f;

		_camPos = glm::vec3(0.0f, 0.0f, 25.0f);
		_lightingData.cameraPosition = glm::vec4(_camPos, 1.0f);

		glm::mat4 view = glm::lookAt(_camPos, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
		glm::mat4 proj = glm::perspective(glm::radians(45.0f), _engine.renderer().getAspectRatio(), 0.1f, 100.0f);
		proj[1][1] *= -1;

		_ubo.view = view;
		_ubo.proj = proj;

		// Generate sphere geometry ONCE
		std::vector<ce::VertexPBR> sphereVertices = MeshGenerator::generateSphere(1.0f, 64, 64);

		// Create grid spheres ONCE during initialization
		for (int row = 0; row < _nrRows; ++row)
		{
			for (int col = 0; col < _nrColumns; ++col)
			{
				size_t sphereId = _engine.renderer().createRenderObject();
				_sphereIds.push_back(sphereId);

				_engine.renderer().configurePushConstants(sphereId, ce::ShaderStageFlags::Fragment, 0, sizeof(MaterialPushConstants));
				_engine.renderer().registerUBO(sphereId, 0, sizeof(UniformBufferObject), ce::ShaderStageFlags::Vertex, "ModelViewProj");
				_engine.renderer().registerUBO(sphereId, 1, sizeof(LightingData), ce::ShaderStageFlags::Fragment, "Lighting", true);
				_engine.renderer().setVertices(sphereId, sphereVertices);
				_engine.renderer().loadShader(sphereId, "pbr_sphere.spv");
				_engine.renderer().finalizeRenderObject(sphereId);
			}
		}

		// Create light spheres ONCE
		for (unsigned int i = 0; i < 4; ++i)
		{
			size_t sphereId = _engine.renderer().createRenderObject();
			_lightSphereIds.push_back(sphereId);

			_engine.renderer().configurePushConstants(sphereId, ce::ShaderStageFlags::Fragment, 0, sizeof(MaterialPushConstants));
			_engine.renderer().registerUBO(sphereId, 0, sizeof(UniformBufferObject), ce::ShaderStageFlags::Vertex, "ModelViewProj");
			_engine.renderer().registerUBO(sphereId, 1, sizeof(LightingData), ce::ShaderStageFlags::Fragment, "Lighting", true);
			_engine.renderer().setVertices(sphereId, sphereVertices);
			_engine.renderer().loadShader(sphereId, "pbr_sphere.spv");
			_engine.renderer().finalizeRenderObject(sphereId);
		}

		_engine.renderer().createCommandBuffers();
		CE_LOG_INFO("Initialized PBR sphere grid: " << _nrRows << "x" << _nrColumns);
	}
