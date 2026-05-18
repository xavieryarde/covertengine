#include "platform/desktop/ce_desktop_window.hpp"

namespace ce::platform
{
	
	void DesktopWindow::cleanup()
	{
		if (_window) 
		{
			SDL_DestroyWindow(_window);
			_window = nullptr;
		}
	#if defined(CE_GFX_VULKAN)
		SDL_Vulkan_UnloadLibrary();
	#endif
		SDL_Quit();
	}

	void DesktopWindow::init(const std::string& appName, int width, int height)
	{

		if (!SDL_Init(SDL_INIT_VIDEO))
		{
			throw std::runtime_error("SDL initialization failed: " + std::string(SDL_GetError()));
		}

		SDL_WindowFlags windowFlags = SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_RESIZABLE;

	#if defined(CE_GFX_VULKAN)
		if (!SDL_Vulkan_LoadLibrary(nullptr))
		{
			throw std::runtime_error("Failed to load Vulkan library: " + std::string(SDL_GetError()));
		}

		windowFlags |= SDL_WINDOW_VULKAN;
	#endif

		_window = SDL_CreateWindow(appName.c_str(), width, height, windowFlags);

		if (!_window) 
		{
			throw std::runtime_error("Window creation failed: " + std::string(SDL_GetError()));
		}

	}

	void DesktopWindow::toggleFullscreen()
	{
		Uint64 flags = SDL_GetWindowFlags(_window);
		if (flags & SDL_WINDOW_FULLSCREEN)
		{
			SDL_SetWindowFullscreen(_window, 0);
		}
		else
		{
			SDL_SetWindowFullscreen(_window, SDL_WINDOW_FULLSCREEN);
		}
	}

	int DesktopWindow::getWidth() const
	{
		int w{};
		SDL_GetWindowSize(_window, &w, nullptr);
		return w;
	}

	int DesktopWindow::getHeight() const
	{
		int h{};
		SDL_GetWindowSize(_window, nullptr, &h);
		return h;
	}

	int DesktopWindow::getWidthInPixels() const
	{
		int w{};
		SDL_GetWindowSizeInPixels(_window, &w, nullptr);
		return w;
	}

	int DesktopWindow::getHeightInPixels() const
	{
		int h{};
		SDL_GetWindowSizeInPixels(_window, nullptr, &h);
		return h;
	}
}