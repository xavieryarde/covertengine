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
		 * @brief Process platform events.
		 * @param isRunning If the application is running.
		 */
		virtual void processEvents(bool& isRunning) = 0;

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
		virtual int getWidth() const = 0;

		/**
		 * @brief Get the current window width in pixels.
		 * @return The window width in pixels.
		 */
		virtual int getWidthInPixels() const = 0;

		/**
		 * @brief Get the current window height.
		 * @return The window height.
		 */
		virtual int getHeight() const = 0;

		/**
		 * @brief Get the current window height in pixels.
		 * @return The window height in pixels.
		 */
		virtual int getHeightInPixels() const = 0;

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

		/**
		 * @brief Get app name
		 * @return The app name
		 */
		virtual const char* getAppName() const = 0;

		/**
		 * @brief Get app version
		 * @return The app version
		 */
		virtual const char* getAppVersion() const = 0;

		/**
		 * @brief Native window wait event
		 */ 
		virtual void waitEvents() = 0;

		/** 
		 * @brief Retrieve the underlying native window handle cast to the requested type
		 * @tparam T The target window handle type
		 * @return The native window object
		 */
		template<typename T>
		inline T getWindow() const { return static_cast<T>(getWindowHelper()); }

		std::function<void(Key)> onKeyDown;
		std::function<void(Key)> onKeyUp;
		std::function<void()> onFramebufferResized;
		std::function<void()> onQuit;
		std::function<void(int, int)> onWindowResized;


	private:

		/**
		 * @brief Retrieve the underlying native window handle.
		 * @return Pointer to the native window object 
		 */
		virtual void* getWindowHelper() const = 0;
	};

	/**
	 * @brief Factory function for creating an window instance.
	 * @return A unique pointer to the window instance.
	 */
	[[nodiscard]] std::unique_ptr<Window> createWindow();
}