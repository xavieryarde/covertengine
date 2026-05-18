#pragma once

#include "core/ce_logger.hpp"
#include "core/ce_shared.hpp"
#include "platform/ce_window.hpp"
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <string>
#include <utility>
#include <iostream>
#include <vulkan/vulkan_raii.hpp>

namespace ce::platform
{
	class DesktopWindow final : public Window
	{
	public:

		/**
		 * @brief Default constructor.
		 */
		DesktopWindow() = default;

		// Delete copy constructor and assignment operator to prevent copying
		DesktopWindow(const DesktopWindow&) = delete;
		DesktopWindow& operator=(const DesktopWindow&) = delete;

		/**
		 * @brief Get Window
		 * @return The Window
		 */
		inline void* getWindow() const override { return _window; }

		/**
		 * @brief Clean up Window resources.
		 */
		void cleanup() override;

		/**
		 * @brief Initialize the Window.
		 * @param appName The name of the application.
		 * @param width The width of the window.
		 * @param height The height of the window.
		 */
		void init(const std::string& appName, int width, int height) override;

		/**
		 * @brief Toggles the window between fullscreen and windowed mode.
		 */
		void toggleFullscreen() override;

		/**
		 * @brief Get the current window width.
		 * @return The window width.
		 */
		virtual int getWidth() const override;

		/**
		 * @brief Get the current window height.
		 * @return The window height.
		 */
		virtual int getHeight() const override;

		/**
		 * @brief Get the current window width in pixels.
		 * @return The window width in pixels.
		 */
		virtual int getWidthInPixels() const override;

		/**
		 * @brief Get the current window height in pixels.
		 * @return The window height in pixels.
		 */
		virtual int getHeightInPixels()const override;

	private:

		SDL_Window* _window;
	};
}