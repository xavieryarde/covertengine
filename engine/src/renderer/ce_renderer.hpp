#pragma once

#include "platform/ce_window.hpp"

namespace ce::renderer
{
	class Renderer
	{
	public:
		/**
		 * @brief Default constructor.
		 */
		Renderer();

		/**
		 * @brief Destructor for proper cleanup.
		 */
		~Renderer();

		Renderer(const Renderer&) = delete;
		Renderer& operator=(const Renderer&) = delete;
		Renderer(Renderer&&) = delete;
		Renderer& operator=(Renderer&&) = delete;

	private:
	};
}