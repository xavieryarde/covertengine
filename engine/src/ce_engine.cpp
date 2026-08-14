#include "ce/ce_engine.hpp"
#include "platform/ce_filesystem.hpp"
#include "platform/ce_window.hpp"
#include "renderer/ce_renderer.hpp"
#include "platform/ce_input.hpp"

namespace ce
{
	Engine::~Engine()
	{
		CE_LOG_DEBUG("Engine destroyed");
	}

	void Engine::init(const AppInfo& appInfo)
	{
		_window = ce::platform::createWindow();
		if (!_window)
			throw std::runtime_error("Failed to create Window object");

		_window->init(appInfo);

		ce::platform::FileSystem::Init(appInfo.creator, appInfo.name);

		_renderer = ce::renderer::createRenderer(_window.get());


		_input = ce::platform::createInput();

		//_window->onFramebufferResized = [this]()
		//{
		//	_renderer->setFramebufferResized(true);
		//};

		_window->onKeyDown = [this](Key k)
		{
			_input->onKeyDown(k);
		};

		_window->onKeyUp = [this](Key k)
		{
			_input->onKeyUp(k);
		};
	}

	void Engine::init(const std::string& appName, int width, int height)
	{
		_window = ce::platform::createWindow();
		_window->init(appName, width, height);

		ce::platform::FileSystem::Init(appName, appName);

		_renderer = ce::renderer::createRenderer(_window.get());


		_input = ce::platform::createInput();

		_window->onFramebufferResized = [this]()
			{
				_renderer->setFramebufferResized(true);
			};

		_window->onKeyDown = [this](Key k)
			{
				_input->onKeyDown(k);
			};

		_window->onKeyUp = [this](Key k)
			{
				_input->onKeyUp(k);
			};
	}
}