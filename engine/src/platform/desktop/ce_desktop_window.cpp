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

	void DesktopWindow::init(const ce::AppInfo& appInfo)
	{

		if (appInfo.name)
		{
			_appName = appInfo.name;
			SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_NAME_STRING, appInfo.name);
		}

		if (appInfo.version)
		{
			_appVersion = appInfo.version;
			SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_VERSION_STRING, appInfo.version);
		}

		if (appInfo.identifier)
			SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_IDENTIFIER_STRING, appInfo.identifier);
		
		if (appInfo.creator)
			SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_CREATOR_STRING, appInfo.creator);

		if (appInfo.copyright)
			SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_COPYRIGHT_STRING, appInfo.copyright);

		if (appInfo.url)
			SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_URL_STRING, appInfo.url);

		if (appInfo.type)
			SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_TYPE_STRING, appInfo.type);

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

		_window = SDL_CreateWindow(appInfo.name, appInfo.width, appInfo.height, windowFlags);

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

	const int& DesktopWindow::getWidth() const
	{
		int w{};
		SDL_GetWindowSize(_window, &w, nullptr);
		return w;
	}

	const int& DesktopWindow::getHeight() const
	{
		int h{};
		SDL_GetWindowSize(_window, nullptr, &h);
		return h;
	}

	const int& DesktopWindow::getWidthInPixels() const
	{
		int w{};
		SDL_GetWindowSizeInPixels(_window, &w, nullptr);
		return w;
	}

	const int& DesktopWindow::getHeightInPixels() const
	{
		int h{};
		SDL_GetWindowSizeInPixels(_window, nullptr, &h);
		return h;
	}
}