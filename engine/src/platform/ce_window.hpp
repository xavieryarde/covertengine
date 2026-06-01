#pragma once

#include <functional>
#include <memory>
#include <string>
#include "ce/ce_types.hpp"
#include <SDL3/SDL.h>

namespace ce::platform
{

	class Window
	{
	public:

		/**
		 * @brief Default constructor.
		 */
		Window() = default;

		/**
		 * @brief Virtual destructor for proper cleanup.
		 */
		virtual ~Window() = default;

		/**
		 * @brief Initialize the Window.
		 * @param appName The name of the application.
		 * @param width The width of the window.
		 * @param height The height of the window.
		 * @return True if initialization was successful, false otherwise.
		 */
		virtual void init(const std::string& appName, int width, int height) = 0;

		/**
		 * @brief Initialize the Window.
		 * @param appInfo The information needed to initialize app
		 * @return True if initialization was successful, false otherwise.
		 */
		virtual void init(const ce::AppInfo& appInfo) = 0;

		/**
		 * @brief Clean up Window resources.
		 */
		virtual void cleanup() = 0;

		/**
		 * @brief Toggles the window between fullscreen and windowed mode.
		 */
		virtual void toggleFullscreen() = 0;

		/**
		 * @brief Get the current window width.
		 * @return The window width.
		 */
		virtual const int& getWidth() const = 0;

		/**
		 * @brief Get the current window width in pixels.
		 * @return The window width in pixels.
		 */
		virtual const int& getWidthInPixels() const = 0;

		/**
		 * @brief Get the current window height.
		 * @return The window height.
		 */
		virtual const int& getHeight() const = 0;

		/**
		 * @brief Get the current window height in pixels.
		 * @return The window height in pixels.
		 */
		virtual const int& getHeightInPixels() const = 0;

		/**
		 * @brief Get the current window size.
		 * @param width Pointer to store the window width.
		 * @param height Pointer to store the window height.
		 */
		virtual void getWindowSize(int* width, int* height) const
		{
			*width = getWidth();
			*height = getHeight();
		}

		/**
		 * @brief Get the current window size in Pixels.
		 * @param width Pointer to store the window width.
		 * @param height Pointer to store the window height.
		 */
		virtual void getWindowSizeInPixels(int* width, int* height) const
		{
			*width = getWidthInPixels();
			*height = getHeightInPixels();
		}

		virtual inline void* getWindow() const = 0;

		/**
		 * @brief Get app name
		 * @return The app name
		 */
		virtual inline const const char* getAppName() const = 0;

		/**
		 * @brief Get app version
		 * @return The app version
		 */
		virtual inline const const char* getAppVersion() const = 0;
	};
}