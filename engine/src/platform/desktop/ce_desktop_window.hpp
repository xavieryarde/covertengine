#pragma once

#include "ce/ce_logger.hpp"
#include "ce/ce_types.hpp"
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
		 * @brief Get app name
		 * @return The app name
		 */
		inline const const char* getAppName() const override { return _appName; }

		/**
		 * @brief Get app name
		 * @return The app name
		 */
		inline const const char* getAppVersion() const override { return _appVersion; }

		/**
		 * @brief Clean up Window resources.
		 */
		void cleanup() override;

		/**
		 * @brief Initialize the Window.
		 * @param appInfo The information needed to initialize app
		 * @return True if initialization was successful, false otherwise.
		 */
		virtual void init(const ce::AppInfo& appInfo) override;

		/**
		 * @brief Toggles the window between fullscreen and windowed mode.
		 */
		void toggleFullscreen() override;

		/**
		 * @brief Get the current window width.
		 * @return The window width.
		 */
		virtual const int& getWidth() const override;

		/**
		 * @brief Get the current window height.
		 * @return The window height.
		 */
		virtual const int& getHeight() const override;

		/**
		 * @brief Get the current window width in pixels.
		 * @return The window width in pixels.
		 */
		virtual const int& getWidthInPixels() const override;

		/**
		 * @brief Get the current window height in pixels.
		 * @return The window height in pixels.
		 */
		virtual const int& getHeightInPixels()const override;

	private:

		SDL_Window* _window;
		const char* _appName;
		const char* _appVersion;
	};
}