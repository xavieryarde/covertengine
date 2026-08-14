#pragma once

#include "ce/ce.hpp"
#include "meshgenerator.hpp"
#include <memory>
#include <optional>
#include <stdexcept>
#include <chrono>
#include <vector>

	// Layout: albedo 16 bytes (vec3 + padding), metallic 16, roughness 20, ao 24 (must match shader)
	struct MaterialPushConstants
	{
		alignas(16) glm::vec3 albedo;
		alignas(4) float metallic;
		alignas(4) float roughness;
		alignas(4) float ao;
	};

	struct UniformBufferObject
	{
		alignas(16) glm::mat4 model;
		alignas(16) glm::mat4 view;
		alignas(16) glm::mat4 proj;
		alignas(16) glm::vec4 normalMatrix0;  // xyz = column 0 of transpose(inverse(model))
		alignas(16) glm::vec4 normalMatrix1;
		alignas(16) glm::vec4 normalMatrix2;
	};

	// Must match shader layout: float4[4] + float4[4] + float4 (each element 16 bytes)
	struct LightingData
	{
		glm::vec4 lightPositions[4];
		glm::vec4 lightColors[4];
		glm::vec4 cameraPosition;
	};

	class Test
	{
	public:

		Test();

		~Test();

		void run();

		bool init();

	private:

		void render();

		void cleanUp();

		void initTriangle();

		void initRectangle();

		void initDepthRectangles();

		void initCube();

		void initModel();

		void initMultipleObjects();

		void initPBRSpheres();

	private:

		bool _isRunning;
		ce::Engine _engine;

		// Render object IDs for multi-object rendering
		size_t _sphere = 0;
		size_t _cube = 0;
		size_t _cubeId = 0;
		size_t _modelId = 0;

		int _nrRows = 0;
		int _nrColumns = 0;
		float _spacing = 0.0f;

		glm::vec3 _lightPositions[4]{};
		glm::vec3 _lightColors[4]{};

		std::vector<size_t> _lightSphereIds;

		std::vector<std::pair<int, int>> _sphereGridPositions;
		std::vector<size_t> _sphereIds;

		glm::vec3 _camPos{};

		LightingData _lightingData{};
		MaterialPushConstants _material{};
		UniformBufferObject _ubo{};
	};