export module Clg.FileStringOutput;
export import Clg.File;
export import Clg.Output;
export import Clg.Concepts;
export import Clg.StringOutputFormat;
export import Clg.Exception;
export import std;


export namespace Clg
{
    class FileStringOutput final :
        public File,
        public Output<std::vector<StringOutputFormat>>
    {
    public:
        using File::PathType;
    public:
        virtual ~FileStringOutput() override;

        FileStringOutput(
            StringLike auto&& path,
            const PathType pathType,
            const std::size_t flushSize,
            const std::ios_base::openmode openMode);

        explicit FileStringOutput(const std::string_view id);
    private:
        FileStringOutput() = delete;
        FileStringOutput(const FileStringOutput&) = delete;
        FileStringOutput& operator=(const FileStringOutput&) = delete;
        FileStringOutput(FileStringOutput&&) noexcept = delete;
        FileStringOutput& operator=(FileStringOutput&&) noexcept = delete;
    public:
        static std::shared_ptr<FileStringOutput> create(
            StringLike auto&& path,
            const PathType pathType, const std::size_t flushSize = 0,
            const std::ios_base::openmode openMode =
            std::ios::out | std::ios::trunc | std::ios::binary);

        static std::shared_ptr<FileStringOutput> create(const std::string_view id);
        virtual void output(const std::vector<StringOutputFormat>& formatted) & override;
    private:
        void writeToFile()&;
    private:
        std::string buffer_;
        std::mutex outputMutex_;
    };
}

namespace Clg
{
    FileStringOutput::FileStringOutput(
        StringLike auto&& path,
        const PathType pathType,
        const std::size_t flushSize,
        const std::ios_base::openmode openMode) :

        File{ std::forward<decltype(path)>(path), pathType, flushSize, openMode }
    {}

    FileStringOutput::FileStringOutput(const std::string_view id) :
        File{ id }
    {}

    FileStringOutput::~FileStringOutput() {
        writeToFile();
    }

    std::shared_ptr<FileStringOutput> FileStringOutput::create(
        StringLike auto&& path,
        const PathType pathType,
        const std::size_t flushSize,
        const std::ios_base::openmode openMode)
    {
        return std::make_shared<FileStringOutput>(std::forward<decltype(path)>(path),
            pathType, flushSize, openMode);
    }

    std::shared_ptr<FileStringOutput> FileStringOutput::create(const std::string_view id) {
        return std::make_shared<FileStringOutput>(id);
    }

    void FileStringOutput::output(const std::vector<StringOutputFormat>& formatted)& {
        const std::lock_guard lock{ outputMutex_ };

        for (const auto& item : formatted) {
            if (item.output && !item.output.value().empty()) {
                buffer_.append(item.output.value());
            }
        }

        if (flushSize_ && buffer_.size() >= flushSize_) {
            writeToFile();
        }
    }

    void FileStringOutput::writeToFile()& {
        file_.write(buffer_.data(), buffer_.size());
        buffer_.clear();
    }
}