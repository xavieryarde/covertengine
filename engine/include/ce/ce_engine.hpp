#pragma once

#include "platform/ce_filesystem.hpp"
#include <memory>

namespace ce
{
	// Forward declaration

	namespace platform
	{
		class Window;
	}

	namespace renderer
	{
		class Renderer;
	}

	class Engine
	{
	public:

		/**
		 * @brief Default constructor.
		 */
		Engine();

		/**
		 * @brief Destructor for proper cleanup.
		 */
		~Engine();

		Engine(const Engine&) = delete;
		Engine& operator=(const Engine&) = delete;
		Engine(Engine&&) = delete;
		Engine& operator=(Engine&&) = delete;

	private:
		std::unique_ptr<ce::platform::Window> _window;
		std::unique_ptr<ce::renderer::Renderer> _renderer;
	};
}