#pragma once

#include <functional>
#include <memory>
#include <string>
#include <SDL3/SDL.h>

#if defined(CE_PLATFORM_DESKTOP)
	#include <platform/desktop/ce_desktop_window.hpp>
#endif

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
		 * @brief Sets the application metadata such as name, version, and identifier.
		 * @param appname The name of the application.
		 * @param appversion The version of the application.
		 * @param appidentifier The unique identifier of the application.
		 */
		void setAppMetadata(const std::string& appname, const std::string& appversion, const std::string& appidentifier)
		{
			SDL_SetAppMetadata(appname.c_str(), appversion.c_str(), appidentifier.c_str());
		}

		/**
		 * @brief Initialize the Window.
		 * @param appName The name of the application.
		 * @param width The width of the window.
		 * @param height The height of the window.
		 * @return True if initialization was successful, false otherwise.
		 */
		virtual void init(const std::string& appName, int width, int height) = 0;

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

		virtual inline void* getWindow() const = 0;
	};

	/**
	 * @brief Factory function for creating a Window instance.
	 * @return A unique pointer to the Window instance.
	 */
	[[nodiscard]] std::unique_ptr<Window> createWindow()
	{
	#if defined(CE_PLATFORM_DESKTOP)
		return std::make_unique<DesktopWindow>();
	#endif
	}
}