#pragma once

#include "ce/ce_logger.hpp"
#include "ce/ce_types.hpp"
#include "platform/ce_window.hpp"
#include "platform/ce_platform_utils.hpp"
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <string>
#include <utility>
#include <iostream>
#include <thread>
#include <chrono>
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
		 * @brief Get app name
		 * @return The app name
		 */
		inline const char* getAppName() const override { return _appName; }

		/**
		 * @brief Get app name
		 * @return The app name
		 */
		inline const char* getAppVersion() const override { return _appVersion; }

		/**
		 * @brief Clean up Window resources.
		 */
		void cleanup() override;

		/**
		 * @brief Initialize the Window.
		 * @param appInfo The information needed to initialize app
		 * @return True if initialization was successful, false otherwise.
		 */
		void init(const ce::AppInfo& appInfo) override;

		/**
		 * @brief Initialize the Window.
		 * @param appName The name of the application.
		 * @param width The width of the window.
		 * @param height The height of the window.
		 * @return True if initialization was successful, false otherwise.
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
		int getWidth() const override;

		/**
		 * @brief Get the current window height.
		 * @return The window height.
		 */
		int getHeight() const override;

		/**
		 * @brief Get the current window width in pixels.
		 * @return The window width in pixels.
		 */
		int getWidthInPixels() const override;

		/**
		 * @brief Get the current window height in pixels.
		 * @return The window height in pixels.
		 */
		int getHeightInPixels() const override;

		/**
		 * @brief Process platform events.
		 * @param isRunning If the application is running.
		 */
		void processEvents(bool& isRunning) override;

		/**
		 * @brief Native window wait event
		 */
		 void waitEvents() override;

	private:

		/**
		 * @brief Get Window
		 * @return The Window
		 */
		inline void* getWindowHelper() const override { return _window; }

		/**
		 * @brief Handles the stop rendering state (e.g., window minimization).
		 */
		void handleStopRendering();

	private:

		SDL_Window* _window = nullptr;
		const char* _appName{};
		const char* _appVersion{};
		bool _isMinimized{};
	};
}