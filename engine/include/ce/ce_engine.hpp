#pragma once

#include "ce_logger.hpp"
#include "ce_types.hpp"
#include <memory>

namespace ce::platform
{
	class Window;
	class Input;
}

namespace ce::renderer
{
	class Renderer;
}

namespace ce
{

	class Engine
	{
	public:

		/**
		 * @brief Default constructor.
		 */
		Engine() = default;

		/**
		 * @brief Destructor for proper cleanup.
		 */
		~Engine();

		Engine(const Engine&) = delete;
		Engine& operator=(const Engine&) = delete;
		Engine(Engine&&) = delete;
		Engine& operator=(Engine&&) = delete;

		void init(const AppInfo& appInfo);

		void init(const std::string& appName, int width, int height);

		platform::Window& window() const { return *_window; }
		renderer::Renderer& renderer() const { return *_renderer; }
		platform::Input& input() const { return *_input; }

	private:
		std::unique_ptr<ce::platform::Window> _window;
		std::unique_ptr<ce::renderer::Renderer> _renderer;
		std::unique_ptr<ce::platform::Input> _input;
	};
}