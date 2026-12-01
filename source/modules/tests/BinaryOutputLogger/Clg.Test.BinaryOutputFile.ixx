export module Clg.Test.BinaryOutputFile;
export import Clg.File;
export import Clg.Output;
export import Clg.Concepts;
export import Clg.StringOutputFormat;
export import Clg.Exception;
export import std;


export namespace Clg::Test
{
    class BinaryOutputFile final :
        public File,
        public Output<std::vector<std::byte>>
    {
    public:
        using File::PathType;
    public:
        virtual ~BinaryOutputFile() override;
    public:
        BinaryOutputFile(
            StringLike auto&& path,
            const PathType pathType,
            const std::size_t flushSize,
            const std::ios_base::openmode openMode);

        explicit BinaryOutputFile(const std::string_view id);
    private:
        BinaryOutputFile() = delete;
        BinaryOutputFile(const BinaryOutputFile&) = delete;
        BinaryOutputFile& operator=(const BinaryOutputFile&) = delete;
        BinaryOutputFile(BinaryOutputFile&&) noexcept = delete;
        BinaryOutputFile& operator=(BinaryOutputFile&&) noexcept = delete;
    public:
        static std::shared_ptr<BinaryOutputFile> create(
            StringLike auto&& path,
            const PathType pathType, const std::size_t flushSize = 0,
            const std::ios_base::openmode openMode =
            std::ios::out | std::ios::trunc | std::ios::binary);

        static std::shared_ptr<BinaryOutputFile> create(const std::string_view id);
        virtual void output(const std::vector<std::byte>& formatted) & override;
    private:
        void writeToFile() &;
    private:
        std::vector<std::byte> buffer_;
        std::mutex outputMutex_;
    };
}

namespace Clg::Test
{
    BinaryOutputFile::BinaryOutputFile(
        StringLike auto&& path,
        const PathType pathType,
        const std::size_t flushSize,
        const std::ios_base::openmode openMode) :

        File{ std::forward<decltype(path)>(path), pathType, flushSize, openMode }
    {}

    BinaryOutputFile::BinaryOutputFile(const std::string_view id) :
        File{ id }
    {}

    BinaryOutputFile::~BinaryOutputFile() {
        writeToFile();
    }

    std::shared_ptr<BinaryOutputFile> BinaryOutputFile::create(
        StringLike auto&& path,
        const PathType pathType,
        const std::size_t flushSize,
        const std::ios_base::openmode openMode)
    {
        return std::make_shared<BinaryOutputFile>(
            std::forward<decltype(path)>(path), pathType, flushSize, openMode);
    }

    std::shared_ptr<BinaryOutputFile> BinaryOutputFile::create(const std::string_view id) {
        return std::make_shared<BinaryOutputFile>(id);
    }

    void BinaryOutputFile::output(const std::vector<std::byte>& formatted) & {
        const std::lock_guard lock{ outputMutex_ };

        buffer_.append_range(formatted);

        if (flushSize_ && buffer_.size() >= flushSize_) {
            writeToFile();
        }
    }

    void BinaryOutputFile::writeToFile() & {
        file_.write(reinterpret_cast<const char*>(buffer_.data()), buffer_.size());
        buffer_.clear();
    }
}