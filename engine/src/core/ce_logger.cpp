#include "core/ce_logger.hpp"
#include <iostream>
#include <chrono>
#include <format>

namespace ce::core
{


    std::ofstream Log::_logFile;

    /**
     * @brief Helper function to get a formatted timestamp string.
     * e.g., [2025-11-04 12:45:00]
     * @return A formatted timestamp string.
     */
    std::string getCurrentTimestamp()
    {
        auto now = std::chrono::system_clock::now();
        auto local_time = std::chrono::zoned_time{ std::chrono::current_zone(), now };
        return std::format("{:%Y-%m-%d %H:%M:%S}", std::chrono::floor<std::chrono::seconds>(local_time.get_local_time()));
    }


    void Log::Init(const std::string& filename)
    {

        // Open the log file in append mode.
        _logFile.open(filename, std::ios::out | std::ios::app);

        if (!_logFile.is_open())
        {
            std::cerr << "[FATAL ERROR] Failed to open log file: " << filename << std::endl;
            return;
        }

        std::string startTime = getCurrentTimestamp();
        _logFile << "--------------------------------------------------\n";
        _logFile << "[" << startTime << "] [INFO] Log session started.\n";
        _logFile.flush(); // Ensure the header is written immediately

        // Also log to console in debug mode
    #ifndef NDEBUG
        std::cout << "[" << startTime << "] [INFO] Log session started. (Debug build)\n";
    #endif
    }

    void Log::Shutdown()
    {
        if (_logFile.is_open())
        {
            std::string endTime = getCurrentTimestamp();
            _logFile << "[" << endTime << "] [INFO] Log session finished.\n";
            _logFile << "--------------------------------------------------\n\n";
            _logFile.flush();

            // Also log to console in debug mode
        #ifndef NDEBUG
            std::cout << "[" << endTime << "] [INFO] Log session finished.\n";
        #endif

            _logFile.close();
        }
    }

    void Log::Write(Level level, const std::string& message)
    {
        // Failsafe in case Init wasn't called or failed
        if (!_logFile.is_open())
        {
        #ifndef NDEBUG
            // Only complain in debug builds
            std::cerr << "[ERROR] Log::Write called before Log::Init or file is closed." << std::endl;
        #endif
            return;
        }

        std::string levelStr;
        switch (level)
        {
            case Level::Debug: levelStr = "[DEBUG]"; break;
            case Level::Info:  levelStr = "[INFO]";  break;
            case Level::Warn:  levelStr = "[WARN]";  break;
            case Level::Error: levelStr = "[ERROR]"; break;
            case Level::Fatal: levelStr = "[FATAL]"; break;
        }

        std::string logLine = "[" + getCurrentTimestamp() + "] " + levelStr + " " + message + "\n";

        _logFile << logLine;
        _logFile.flush();

        // Write to Console (Debug builds only)
    #ifndef NDEBUG
        if (level == Level::Error || level == Level::Fatal)
        {
            std::cerr << logLine;
        }
        else
        {
            std::cout << logLine;
        }
    #endif
    }

}