#pragma once

#include <string>
#include <fstream>
#include <sstream>
#include <iostream>

namespace ce::core
{
    class Log
    {
    public:
        enum class Level
        {
            Debug,   ///< Debug information (only in debug builds)
            Info,    ///< General information (only in debug builds)
            Warn,    ///< Warning messages (always logged)
            Error,   ///< Error messages (always logged)  
            Fatal    ///< Fatal error messages (always logged)
        };

        /**
         * @brief Call this once at the start of your application.
         * Opens the log file.
         * @param filename The name of the log file to create.
         */
        static void Init(const std::string& filename);

        /**
         * @brief Call this once at the end of your application.
         * Closes the log file.
         */
        static void Shutdown();

        /**
         * @brief The internal function that performs the logging.
         * @param level The log level (Info, Warn, Error).
         * @param message The message to write.
         */
        static void Write(Level level, const std::string& message);

    private:

        static std::ofstream _logFile;  ///< Output file stream for logging
    };

}


// --- LOGGING MACROS ---
// This is what you should use in your code.
// They support stream-style inputs, e.g.:
// CE_LOG_INFO("Window created with size " << width << "x" << height);

/**
 * @brief Logs a FATAL message.
 * Always enabled. Writes to file in all builds.
 * In Debug builds, also writes to std::cerr.
 */
#define CE_LOG_FATAL(msg) \
    do { \
        std::stringstream ss; \
        ss << msg; \
        ce::core::Log::Write(ce::core::Log::Level::Fatal, ss.str()); \
    } while(0)

 /**
  * @brief Logs an ERROR message.
  * Always enabled. Writes to file in all builds.
  * In Debug builds, also writes to std::cerr.
  */
#define CE_LOG_ERROR(msg) \
    do { \
        std::stringstream ss; \
        ss << msg; \
        ce::core::Log::Write(ce::core::Log::Level::Error, ss.str()); \
    } while(0)

  /**
   * @brief Logs a WARNING message.
   * Always enabled. Writes to file in all builds.
   * In Debug builds, also writes to std::cout.
   */
#define CE_LOG_WARN(msg) \
    do { \
        std::stringstream ss; \
        ss << msg; \
        ce::core::Log::Write(ce::core::Log::Level::Warn, ss.str()); \
    } while(0)


#ifdef NDEBUG
   /**
    * @brief Logs a DEBUG message.
    * This macro is *disabled* in Release builds (compiles to nothing)
    * for zero performance cost.
    */
#define CE_LOG_DEBUG(msg) (void)0 

#else
   /**
    * @brief Logs a DEBUG message.
    * This macro is *enabled* in Debug builds.
    * Writes to file and std::cout.
    */
#define CE_LOG_DEBUG(msg) \
        do { \
            std::stringstream ss; \
            ss << msg; \
            ce::core::Log::Write(ce::core::Log::Level::Debug, ss.str()); \
        } while(0)

#endif


#ifdef NDEBUG
    /**
     * @brief Logs an INFO message.
     * This macro is *disabled* in Release builds (compiles to nothing)
     * for zero performance cost.
     */
#define CE_LOG_INFO(msg) (void)0 

#else
    /**
     * @brief Logs an INFO message.
     * This macro is *enabled* in Debug builds.
     * Writes to file and std::cout.
     */
#define CE_LOG_INFO(msg) \
        do { \
            std::stringstream ss; \
            ss << msg; \
            ce::core::Log::Write(ce::core::Log::Level::Info, ss.str()); \
        } while(0)

#endif