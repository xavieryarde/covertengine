#include "ce/ce_logger.hpp"
#include "test.hpp"
#include <iostream>
#include <cstdlib>
#include <stdexcept>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

int main(int argc, char* argv[])
{
	ce::core::Log::Init("test.log.txt");
	CE_LOG_INFO("Starting game");

	int exitCode = EXIT_SUCCESS;

	try
	{
		Test app{};

		if (!app.init())
		{
			CE_LOG_FATAL("Game initialization failed");
			exitCode = EXIT_FAILURE;
		}

		app.run();

	}
	catch (const std::exception& e)
	{
		CE_LOG_FATAL("Unhandled exception in main: " << e.what());
		exitCode = EXIT_FAILURE;
	}

	ce::core::Log::Shutdown();
	return exitCode;
}
