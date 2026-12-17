module;
#include <windows.h>

export module Clg.File;
export import Clg.Concepts;
export import Clg.Exception;
export import std;


export namespace Clg
{
    class File {
    public:
        enum class PathType { Relative, Temp };
    public:
        virtual ~File();
    public:
        File(
            StringLike auto&& path,
            const PathType pathType,
            const std::size_t flushSize,
            const std::ios_base::openmode openMode);

        explicit File(const std::string_view id);
    private:
        File() = delete;
        File(const File&) = delete;
        File& operator=(const File&) = delete;
        File(File&&) noexcept = delete;
        File& operator=(File&&) noexcept = delete;
    private:
        void openFile()&;
        void parseCmdConfig(const std::string_view id)&;
        void parseCmdTokens()&;
        static std::string toMultiByte(const std::wstring_view text);
        void parsePath(const std::string_view id, const std::string_view token)&;
        void parsePathType(const std::string_view id, const std::string_view token)&;
        void parseFlushSize(const std::string_view id, const std::string_view token)&;
        void parseOpenMode(const std::string_view id, const std::string_view token)&;
    protected:
        std::ofstream file_;
        std::size_t flushSize_{};
    private:
        inline static std::mutex pathMutex_;
        inline static std::unordered_set<std::string> paths_;

        std::string path_;
        PathType pathType_{ PathType::Relative };
        std::ios_base::openmode openMode_{};
        std::vector<std::string> tokens_;
        std::string finalPath_;
    };
}

namespace Clg
{
    File::File(
        StringLike auto&& path,
        const PathType pathType,
        const std::size_t flushSize,
        const std::ios_base::openmode openMode) :

        path_{ std::forward<decltype(path)>(path) },
        pathType_{ pathType },
        flushSize_{ flushSize },
        openMode_{ openMode }
    {
        if (path_.empty()) {
            Exception{
                "`path` is empty.",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }
        openFile();
    }

    File::File(const std::string_view id) {
        parseCmdConfig(id);
        openFile();
    }

    File::~File() {
        const std::lock_guard lock{ pathMutex_ };
        paths_.erase(finalPath_);
    }

    void File::openFile()& {
        std::filesystem::path systemPath{ path_ };

        if (!systemPath.is_absolute()) {
            switch (pathType_) {
            case PathType::Relative:
                systemPath = std::filesystem::current_path() / path_;
                break;
            case PathType::Temp:
                systemPath = std::filesystem::temp_directory_path() / path_;
                break;
            default:
                Exception{
                    "unknown PathType value.",
                    Exception::Throwing::Allow,
                    Exception::FullDescription::Allow
                };
            }
        }

        if (!systemPath.has_filename()) {
            Exception{
                "Invalid `path` (missing filename).",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }

        if (systemPath.has_parent_path()) {
            try {
                std::filesystem::create_directories(systemPath.parent_path());
            }
            catch (const std::filesystem::filesystem_error& e) {
                Exception{
                    "Cannot create directory: " + systemPath.parent_path().string() +
                        " reason: " + e.what(),
                    Exception::Throwing::Allow,
                    Exception::FullDescription::Allow
                };
            }
        }

        const std::lock_guard lock{ pathMutex_ };
        finalPath_ = systemPath.string();
        if (paths_.contains(finalPath_)) {
            Exception{
                "`path` is already in use.",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }
        paths_.emplace(finalPath_);

        file_.open(systemPath, openMode_);
        if (!file_.is_open()) {
            Exception{
                std::format("Failed to open `file` for writing. `path`: {}.", path_),
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }
    }

    void File::parseCmdConfig(const std::string_view id)& {
        if (id.empty()) {
            Exception{
                "`id` is empty.",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }

        parseCmdTokens();

        for (const auto& token : tokens_ | std::views::drop(1)) {
            parsePath(id, token);
            parsePathType(id, token);
            parseFlushSize(id, token);
            parseOpenMode(id, token);
        }
    }

    void File::parseCmdTokens()& {
        int count{};
        const auto args = CommandLineToArgvW(GetCommandLineW(), &count);

        if (!args) {
            Exception{
                "`CommandLineToArgvW` failed.",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }

        for (int i{}; i < count; ++i) {
            tokens_.push_back(toMultiByte(args[i]));
        }

        if (LocalFree(args)) {
            Exception{
                "`LocalFree` failed.",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }
    }

    std::string File::toMultiByte(const std::wstring_view text) {
        if (text.empty()) {
            Exception{
                "`text` is empty.",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }

        const auto size = WideCharToMultiByte(
            CP_UTF8, 
            0, 
            text.data(),
            static_cast<int>(text.size()), 
            nullptr, 
            0, 
            nullptr, 
            nullptr);

        if (!size) {
            Exception{
                "`WideCharToMultiByte` could not calculate buffer size.",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }

        std::string converted(size, '\0');
        if (!WideCharToMultiByte(
            CP_UTF8,
            0,
            text.data(),
            static_cast<int>(text.size()),
            converted.data(),
            size,
            nullptr,
            nullptr))
        {
            Exception{
                "`WideCharToMultiByte` conversion failed.",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }

        return converted;
    }

    void File::parsePath(const std::string_view id, const std::string_view token)& {
        const auto key = "--" + std::string{ id } + ".path=";
        if (!token.contains(key)) {
            return;
        }

        const auto value = token.substr(key.size(), token.size() - key.size());
        if (value.empty()) {
            Exception{
                std::format("`path` is empty for `id`: {}. `token`: {}.", id, token),
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }

        path_ = value;
    }

    void File::parsePathType(const std::string_view id, const std::string_view token)& {
        const auto key = "--" + std::string{ id } + ".pathType=";
        if (!token.contains(key)) {
            return;
        }

        const auto value = token.substr(key.size(), token.size() - key.size());
        if (value.empty()) {
            Exception{
                std::format("`pathType` is empty for `id`: {}. `token`: {}.", id, token),
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }

        if (value.contains("Relative")) {
            pathType_ = PathType::Relative;
        }
        else if (value.contains("Temp")) {
            pathType_ = PathType::Temp;
        }
        else {
            Exception{
                std::format("Invalid `pathType` value: {}. For `id`: {}. `token`: {}.",
                    value, id, token),
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }
    }

    void File::parseFlushSize(const std::string_view id, const std::string_view token)& {
        const auto key = "--" + std::string{ id } + ".flushSize=";
        if (!token.contains(key)) {
            return;
        }

        const auto value = token.substr(key.size(), token.size() - key.size());
        if (value.empty()) {
            Exception{
                std::format("`flushSize` is empty for `id`: {}. `token`: {}.", id,
                    token),
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }

        const auto [ptr, ec] = std::from_chars(value.data(), value.data() + value.size(), flushSize_);
        if (ec != std::errc{}) {
            Exception{
                std::format("Invalid `flushSize` value: {}. For `id`: {}. `token`: {}.",
                    value, id, token),
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }
    }

    void File::parseOpenMode(const std::string_view id, const std::string_view token)& {
        const auto key = "--" + std::string{ id } + ".openMode=";
        if (!token.contains(key)) {
            return;
        }

        const auto value = token.substr(key.size(), token.size() - key.size());
        if (value.empty()) {
            Exception{
                std::format("`openMode` is empty for `id`: {}. `token`: {}.", id, token),
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }

        static constexpr std::array<std::pair<std::string_view, std::ios_base::openmode>, 7> pairs{ {
            { "app", std::ios::app },
            { "binary", std::ios::binary },
            { "in", std::ios::in },
            { "out", std::ios::out },
            { "trunc", std::ios::trunc },
            { "ate", std::ios::ate },
            { "noreplace", std::ios::noreplace }
        } };

        for (const auto& pair : pairs) {
            if (value.contains(pair.first)) {
                openMode_ |= pair.second;
            }
        }

        if (!openMode_) {
            Exception{
                std::format("Invalid `openMode` value: {}. For `id`: {}. `token`: {}.",
                    value, id, token),
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }
    }
}