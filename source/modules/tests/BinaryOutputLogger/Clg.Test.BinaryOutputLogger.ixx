export module Clg.Test.BinaryOutputLogger;
export import Clg.Logger;

export import Clg.InfoEntry;
export import Clg.WarningEntry;
export import Clg.ErrorEntry;
export import Clg.Test.ValueEntry;

export import Clg.TimePointField;
export import Clg.MessageField;
export import Clg.ErrorCodeField;

export import Clg.FileStringOutput;
export import Clg.ConsoleStringOutput;
export import Clg.DebugStringOutput;
export import Clg.Test.BinaryOutputFile;

export import std;


export namespace Clg::Test
{
    class BinaryOutputLogger :
        public
            Logger<
                InfoEntry<
                    TimePointField, MessageField
                >,
                WarningEntry<
                    TimePointField, MessageField
                >,
                ErrorEntry<
                    TimePointField, MessageField, ErrorCodeField
                >,
                ValueEntry
            >
    {
    public:
        BinaryOutputLogger(
            StringLike auto&& loggerName,
            ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
            const Queue::Scheme queueScheme,
            const std::size_t queueCapacity);
    public:
        static std::shared_ptr<BinaryOutputLogger> create(
            StringLike auto&& loggerName,
            ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
            const Queue::Scheme queueScheme = Queue::Scheme::Bound,
            const std::size_t queueCapacity = 1024);
    private:
        void createOutputs() &;
        void tune() &;
        void tuneInfoEntry() &;
        void tuneWarningEntry() &;
        void tuneErrorEntry() &;
        void tuneValueEntry() &;
    private:
        std::shared_ptr<Output<>> console_;
        std::shared_ptr<Output<>> file_;
        std::shared_ptr<Output<>> debug_;
        std::shared_ptr<Output<std::vector<std::byte>>> binaryFile_;
    };
}

namespace Clg::Test
{
    BinaryOutputLogger::BinaryOutputLogger(
        StringLike auto&& loggerName,
        ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
        const Queue::Scheme queueScheme, 
        const std::size_t queueCapacity) :

        Logger<
            InfoEntry<
                TimePointField, MessageField
            >,
            WarningEntry<
                TimePointField, MessageField
            >,
            ErrorEntry<
                TimePointField, MessageField, ErrorCodeField
            >,
            ValueEntry
        >{ std::forward<decltype(loggerName)>(loggerName),
           std::forward<decltype(exceptionQueue)>(exceptionQueue), queueScheme, queueCapacity }
    {
        createOutputs();
        tune();
    }

    std::shared_ptr<BinaryOutputLogger> BinaryOutputLogger::create(
        StringLike auto&& loggerName, 
        ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
        const Queue::Scheme queueScheme,
        const std::size_t queueCapacity)
    {
        return std::make_shared<BinaryOutputLogger>(
            std::forward<decltype(loggerName)>(loggerName),
            std::forward<decltype(exceptionQueue)>(exceptionQueue),
            queueScheme, queueCapacity
        );
    }

    void BinaryOutputLogger::createOutputs() & {
        console_ = ConsoleStringOutput::create(
            ConsoleDesc{
                .consoleTitle{ L"BinaryOutputLogger" },
                .fontFaceName{ L"Cascadia Mono" }
            }
        );

        file_ = FileStringOutput::create("BinaryOutputLogger 1.txt",
            FileStringOutput::PathType::Relative);

        debug_ = DebugStringOutput::create();

        binaryFile_ = BinaryOutputFile::create("BinaryOutputLogger 2.txt", 
            BinaryOutputFile::PathType::Relative);
    }

    void BinaryOutputLogger::tune() & {
        tuneInfoEntry();
        tuneWarningEntry();
        tuneErrorEntry();
        tuneValueEntry();
    }

    void BinaryOutputLogger::tuneInfoEntry() & {
        const auto entry = static_cast<InfoEntry<TimePointField, MessageField>*>(this);

        entry->TimePointField::enable();
        entry->MessageField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });

        entry->OutputManager::outputs(file_, console_);
    }

    void BinaryOutputLogger::tuneWarningEntry() & {
        const auto entry = static_cast<WarningEntry<TimePointField, MessageField>*>(this);

        entry->TimePointField::enable();
        entry->MessageField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });

        entry->OutputManager::outputs(file_, console_);
    }

    void BinaryOutputLogger::tuneErrorEntry() & {
        const auto entry = static_cast<ErrorEntry<TimePointField, MessageField, ErrorCodeField>*>(this);

        entry->TimePointField::enable();
        entry->MessageField::enable();
        entry->ErrorCodeField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });
        entry->ErrorCodeField::padding(Padding{ .breakAfter{ 1 } });

        entry->OutputManager::outputs(debug_, file_, console_);
    }

    void BinaryOutputLogger::tuneValueEntry() & {
        const auto entry = static_cast<ValueEntry*>(this);

        entry->OutputManager::outputs(binaryFile_);
    }
}