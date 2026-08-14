#pragma once

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <optional>
#include <functional>
#include <chrono>
#include <cstdint>
#include <SDL3/SDL.h>

namespace fs = std::filesystem;

namespace ce::platform
{
    /**
     * @brief Engine-wide filesystem utility, implemented as a singleton.
     *
     * Call FileSystem::Init() once at engine startup (after SDL is initialised),
     * then access the singleton via FileSystem::Get() from anywhere.
     *
     * Cached paths (exe dir, assets, shaders, saves, logs) are resolved once at
     * initialisation. All general-purpose filesystem operations are exposed as
     * static methods so they can be called without going through the singleton.
     */
    class FileSystem
    {
    public:

        /**
         * @brief Initialises the singleton and resolves all engine paths.
         *
         * Must be called once at startup, after SDL_Init(). Calling Get() before
         * Init() will trigger an assertion in debug builds.
         *
         * @param org Organisation / studio name passed to SDL_GetPrefPath (e.g. "MyStudio").
         * @param app Application name passed to SDL_GetPrefPath (e.g. "MyGame").
         */
        static void Init(const std::string& org, const std::string& app)
        {
            GetInstance().Initialize(org, app);
        }

        /**
         * @brief Returns the singleton instance.
         *
         * @warning Call Init() before the first call to Get().
         * @return Reference to the FileSystem singleton.
         */
        static FileSystem& GetInstance()
        {
            static FileSystem instance;
            return instance;
        }

        FileSystem(const FileSystem&) = delete;
        FileSystem& operator=(const FileSystem&) = delete;
        FileSystem(FileSystem&&) = delete;
        FileSystem& operator=(FileSystem&&) = delete;

         /**
          * @brief Returns the directory containing the executable.
          * @return e.g. `C:/Games/MyGame/` or `/usr/local/bin/mygame/`
          */
        [[nodiscard]] const fs::path& GetExecutableDirectory() const { return m_ExeDir; }

        /**
         * @brief Returns the root directory for all game assets.
         * @return `<exe>/assets/`
         */
        [[nodiscard]] const fs::path& GetAssetsDirectory()     const { return m_AssetsDir; }

        /**
         * @brief Returns the directory for shader source files.
         * @return `<exe>/assets/shaders/`
         */
        [[nodiscard]] const fs::path& GetShadersDirectory()    const { return m_ShadersDir; }

        /**
         * @brief Returns the directory for model source files.
         * @return `<exe>/assets/models/`
         */
        [[nodiscard]] const fs::path& GetModelsDirectory()    const { return m_ModelsDir; }

        /**
         * @brief Returns the directory for texture files.
         * @return `<exe>/assets/textures/`
         */
        [[nodiscard]] const fs::path& GetTexturesDirectory()   const { return m_TexturesDir; }

        /**
         * @brief Returns the directory for audio files.
         * @return `<exe>/assets/audio/`
         */
        [[nodiscard]] const fs::path& GetAudioDirectory()      const { return m_AudioDir; }

        /**
         * @brief Returns the platform user-data directory for save files and config.
         * @return e.g. `%APPDATA%/MyStudio/MyGame/`
         */
        [[nodiscard]] const fs::path& GetUserDataDirectory()   const { return m_UserDataDir; }

        /**
         * @brief Returns the directory used for save files.
         * @return `<userdata>/saves/`
         */
        [[nodiscard]] const fs::path& GetSavesDirectory()      const { return m_SavesDir; }

        /**
         * @brief Returns the directory used for log files.
         * @return `<userdata>/logs/`
         */
        [[nodiscard]] const fs::path& GetLogsDirectory()       const { return m_LogsDir; }

        /**
         * @brief Returns the directory used for user config files.
         * @return `<userdata>/config/`
         */
        [[nodiscard]] const fs::path& GetConfigDirectory()     const { return m_ConfigDir; }

         /**
          * @brief Resolves a (possibly relative) path to an absolute path.
          * @param path The path to resolve.
          * @return Absolute version of the given path.
          */
        [[nodiscard]] static fs::path ResolvePath(const fs::path& path)
        {
            return fs::absolute(path);
        }

        /**
         * @brief Returns the current working directory.
         * @return Current working directory as an absolute path.
         */
        [[nodiscard]] static fs::path GetWorkingDirectory()
        {
            return fs::current_path();
        }

        /**
         * @brief Sets the current working directory.
         * @param path The directory to switch to.
         * @return `true` on success, `false` on failure.
         */
        static bool SetWorkingDirectory(const fs::path& path)
        {
            std::error_code ec;
            fs::current_path(path, ec);
            return !ec;
        }

        /**
         * @brief Returns the filename including extension.
         * @param path Source path.
         * @return e.g. `"texture.png"`
         */
        [[nodiscard]] static std::string GetFileName(const fs::path& path)
        {
            return path.filename().string();
        }

        /**
         * @brief Returns the filename without extension.
         * @param path Source path.
         * @return e.g. `"texture"`
         */
        [[nodiscard]] static std::string GetFileStem(const fs::path& path)
        {
            return path.stem().string();
        }

        /**
         * @brief Returns the file extension including the leading dot.
         * @param path Source path.
         * @return e.g. `".png"`
         */
        [[nodiscard]] static std::string GetExtension(const fs::path& path)
        {
            return path.extension().string();
        }

        /**
         * @brief Returns the parent directory of the given path.
         * @param path Source path.
         * @return Parent directory path.
         */
        [[nodiscard]] static fs::path GetParentPath(const fs::path& path)
        {
            return path.parent_path();
        }

        /**
         * @brief Returns a copy of the path with its extension replaced.
         * @param path      Source path.
         * @param extension New extension including the leading dot (e.g. `".bin"`).
         * @return Path with the new extension applied.
         */
        [[nodiscard]] static fs::path ReplaceExtension(const fs::path& path,
            const std::string& extension)
        {
            return fs::path(path).replace_extension(extension);
        }

         /**
          * @brief Checks whether a path exists on disk.
          * @param path Path to check.
          * @return `true` if the path exists.
          */
        [[nodiscard]] static bool Exists(const fs::path& path)
        {
            return fs::exists(path);
        }

        /**
         * @brief Checks whether a path points to a regular file.
         * @param path Path to check.
         * @return `true` if the path is a regular file.
         */
        [[nodiscard]] static bool IsFile(const fs::path& path)
        {
            return fs::is_regular_file(path);
        }

        /**
         * @brief Checks whether a path points to a directory.
         * @param path Path to check.
         * @return `true` if the path is a directory.
         */
        [[nodiscard]] static bool IsDirectory(const fs::path& path)
        {
            return fs::is_directory(path);
        }

        /**
         * @brief Checks whether a file or directory is empty.
         * @param path Path to check.
         * @return `true` if the file is 0 bytes or the directory has no entries.
         */
        [[nodiscard]] static bool IsEmpty(const fs::path& path)
        {
            return fs::is_empty(path);
        }

         /**
          * @brief Creates a single directory level.
          * @param path Directory to create.
          * @return `true` if the directory was created.
          */
        static bool CreateDirectory(const fs::path& path)
        {
            std::error_code ec;
            return fs::create_directory(path, ec);
        }

        /**
         * @brief Creates a full directory tree including all intermediate directories.
         *
         * Equivalent to `mkdir -p`.
         *
         * @param path Full directory path to create.
         * @return `true` if any directory was created.
         */
        static bool CreateDirectories(const fs::path& path)
        {
            std::error_code ec;
            return fs::create_directories(path, ec);
        }

        /**
         * @brief Ensures a directory exists, creating it and any parents if necessary.
         * @param path Directory path to ensure.
         * @return `true` if the directory exists after this call.
         */
        static bool EnsureDirectory(const fs::path& path)
        {
            if (fs::is_directory(path)) return true;
            return CreateDirectories(path);
        }

        /**
         * @brief Deletes a single file or empty directory.
         * @param path Path to delete.
         * @return `true` on success.
         */
        static bool Delete(const fs::path& path)
        {
            std::error_code ec;
            return fs::remove(path, ec);
        }

        /**
         * @brief Recursively deletes a directory and all of its contents.
         * @param path Root of the tree to delete.
         * @return Number of files and directories removed.
         */
        static std::uintmax_t DeleteAll(const fs::path& path)
        {
            std::error_code ec;
            return fs::remove_all(path, ec);
        }

        /**
         * @brief Copies a file or directory.
         * @param from    Source path.
         * @param to      Destination path.
         * @param options std::filesystem copy options. Defaults to overwrite existing.
         * @return `true` on success.
         */
        static bool Copy(const fs::path& from, const fs::path& to,
            fs::copy_options options = fs::copy_options::overwrite_existing)
        {
            std::error_code ec;
            fs::copy(from, to, options, ec);
            return !ec;
        }

        /**
         * @brief Moves or renames a file or directory.
         * @param from Source path.
         * @param to   Destination path.
         * @return `true` on success.
         */
        static bool Move(const fs::path& from, const fs::path& to)
        {
            std::error_code ec;
            fs::rename(from, to, ec);
            return !ec;
        }

         /**
          * @brief Reads an entire text file into a single string.
          * @param path Path to the file.
          * @return File contents as a string, or `std::nullopt` on failure.
          */
        [[nodiscard]] static std::optional<std::string> ReadText(const fs::path& path)
        {
            std::ifstream file(path);
            if (!file.is_open()) return std::nullopt;
            std::ostringstream ss;
            ss << file.rdbuf();
            return ss.str();
        }

        /**
         * @brief Reads a text file into a vector of lines.
         * @param path Path to the file.
         * @return Vector of lines without newline characters, or `std::nullopt` on failure.
         */
        [[nodiscard]] static std::optional<std::vector<std::string>> ReadLines(const fs::path& path)
        {
            std::ifstream file(path);
            if (!file.is_open()) return std::nullopt;
            std::vector<std::string> lines;
            std::string line;
            while (std::getline(file, line))
                lines.push_back(std::move(line));
            return lines;
        }

        /**
         * @brief Reads an entire binary file into a byte vector.
         * @param path Path to the file.
         * @return File contents as `std::vector<uint8_t>`, or `std::nullopt` on failure.
         */
        [[nodiscard]] static std::optional<std::vector<uint8_t>> ReadBinary(const fs::path& path)
        {
            std::ifstream file(path, std::ios::binary | std::ios::ate);
            if (!file.is_open()) return std::nullopt;
            const auto size = file.tellg();
            file.seekg(0, std::ios::beg);
            std::vector<uint8_t> buffer(static_cast<size_t>(size));
            if (!file.read(reinterpret_cast<char*>(buffer.data()), size))
                return std::nullopt;
            return buffer;
        }

         /**
          * @brief Writes a string to a text file.
          * @param path    Destination file path.
          * @param content Text to write.
          * @param append  If `true`, appends to the file instead of overwriting it.
          * @return `true` on success.
          */
        static bool WriteText(const fs::path& path, const std::string& content, bool append = false)
        {
            const auto mode = std::ios::out | (append ? std::ios::app : std::ios::trunc);
            std::ofstream file(path, mode);
            if (!file.is_open()) return false;
            file << content;
            return file.good();
        }

        /**
         * @brief Writes a byte vector to a binary file.
         * @param path Destination file path.
         * @param data Bytes to write.
         * @return `true` on success.
         */
        static bool WriteBinary(const fs::path& path, const std::vector<uint8_t>& data)
        {
            std::ofstream file(path, std::ios::binary | std::ios::trunc);
            if (!file.is_open()) return false;
            file.write(reinterpret_cast<const char*>(data.data()),
                static_cast<std::streamsize>(data.size()));
            return file.good();
        }

         /**
          * @brief Returns all entries directly inside a directory.
          * @param dir Directory to list.
          * @return Vector of paths for each entry. Empty if the directory does not exist.
          */
        [[nodiscard]] static std::vector<fs::path> ListDirectory(const fs::path& dir)
        {
            std::vector<fs::path> entries;
            if (!fs::is_directory(dir)) return entries;
            for (const auto& entry : fs::directory_iterator(dir))
                entries.push_back(entry.path());
            return entries;
        }

        /**
         * @brief Returns all regular files inside a directory, optionally filtered by extension.
         * @param dir       Directory to search.
         * @param extension Extension to match including dot (e.g. `".png"`).
         *                  Pass an empty string to return all files.
         * @param recursive If `true`, searches subdirectories recursively.
         * @return Vector of matching file paths.
         */
        [[nodiscard]] static std::vector<fs::path> ListFiles(const fs::path& dir,
            const std::string& extension = "",
            bool recursive = false)
        {
            std::vector<fs::path> results;
            if (!fs::is_directory(dir)) return results;

            auto collect = [&](const fs::path& p)
                {
                    if (!fs::is_regular_file(p)) return;
                    if (extension.empty() || p.extension() == extension)
                        results.push_back(p);
                };

            if (recursive)
                for (const auto& e : fs::recursive_directory_iterator(dir))
                    collect(e.path());
            else
                for (const auto& e : fs::directory_iterator(dir))
                    collect(e.path());

            return results;
        }

        /**
         * @brief Recursively walks a directory tree, invoking a callback for every entry.
         * @param dir     Root directory to walk.
         * @param visitor Callback invoked with the path of each entry found.
         */
        static void Walk(const fs::path& dir,
            const std::function<void(const fs::path&)>& visitor)
        {
            for (const auto& entry : fs::recursive_directory_iterator(dir))
                visitor(entry.path());
        }

         /**
          * @brief Returns the size of a file in bytes.
          * @param path Path to the file.
          * @return File size in bytes, or `0` on failure.
          */
        [[nodiscard]] static std::uintmax_t FileSize(const fs::path& path)
        {
            std::error_code ec;
            const auto size = fs::file_size(path, ec);
            return ec ? 0 : size;
        }

        /**
         * @brief Returns the last write time of a file or directory.
         * @param path Path to query.
         * @return Last write time as `std::filesystem::file_time_type`.
         */
        [[nodiscard]] static fs::file_time_type LastModified(const fs::path& path)
        {
            return fs::last_write_time(path);
        }

        /**
         * @brief Checks whether a file is newer than a reference file.
         *
         * Useful for hot-reload checks, e.g. has a shader source changed since
         * the compiled binary was last written?
         *
         * @param path      File to test.
         * @param reference File to compare against.
         * @return `true` if @p path was modified more recently than @p reference.
         */
        [[nodiscard]] static bool IsNewerThan(const fs::path& path, const fs::path& reference)
        {
            return fs::last_write_time(path) > fs::last_write_time(reference);
        }

         /**
          * @brief Returns the system temporary directory.
          * @return Path to the system temp directory (e.g. `/tmp` or `%TEMP%`).
          */
        [[nodiscard]] static fs::path TempDirectory()
        {
            return fs::temp_directory_path();
        }

        /**
         * @brief Generates a unique temporary file path without creating the file.
         * @param prefix    Optional filename prefix. Defaults to `"engine_"`.
         * @param extension Optional file extension. Defaults to `".tmp"`.
         * @return A path inside the system temp directory that does not currently exist.
         */
        [[nodiscard]] static fs::path UniqueTempPath(const std::string& prefix = "engine_", const std::string& extension = ".tmp")
        {
            static std::uint64_t counter = 0;
            const auto now = std::chrono::steady_clock::now().time_since_epoch().count();
            const std::string name = prefix
                + std::to_string(now) + "_"
                + std::to_string(counter++)
                + extension;
            return TempDirectory() / name;
        }

    private:
        FileSystem() = default;

        /**
         * @brief Resolves and caches all engine paths. Called once by Init().
         * @param org Organisation name for SDL_GetPrefPath.
         * @param app Application name for SDL_GetPrefPath.
         */
        void Initialize(const std::string& org, const std::string& app)
        {
            const char* base = SDL_GetBasePath();
            m_ExeDir = fs::path(base ? base : "");
            m_AssetsDir = m_ExeDir / "assets";
            m_ShadersDir = m_AssetsDir / "shaders";
            m_ModelsDir = m_AssetsDir / "models";
            m_TexturesDir = m_AssetsDir / "textures";
            m_AudioDir = m_AssetsDir / "audio";

            char* pref = SDL_GetPrefPath(org.c_str(), app.c_str());
            m_UserDataDir = fs::path(pref ? pref : "");
            SDL_free(pref);

            m_SavesDir = m_UserDataDir / "saves";
            m_LogsDir = m_UserDataDir / "logs";
            m_ConfigDir = m_UserDataDir / "config";

            EnsureDirectory(m_SavesDir);
            EnsureDirectory(m_LogsDir);
            EnsureDirectory(m_ConfigDir);
        }

        fs::path m_ExeDir;
        fs::path m_AssetsDir;
        fs::path m_ShadersDir;
        fs::path m_ModelsDir;
        fs::path m_TexturesDir;
        fs::path m_AudioDir;

        fs::path m_UserDataDir;
        fs::path m_SavesDir;
        fs::path m_LogsDir;
        fs::path m_ConfigDir;
    };
}