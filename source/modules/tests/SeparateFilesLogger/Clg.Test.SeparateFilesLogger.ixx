export module Clg.Test.SeparateFilesLogger;
export import Clg.Logger;

export import Clg.InfoEntry;
export import Clg.ErrorEntry;

export import Clg.TimePointField;
export import Clg.MessageField;
export import Clg.ErrorCodeField;

export import Clg.FileStringOutput;
export import Clg.ConsoleStringOutput;
export import Clg.DebugStringOutput;

export import std;


export namespace Clg::Test
{
    class SeparateFilesLogger :
        public 
            Logger<
                InfoEntry<
                    TimePointField, MessageField
                >,
                ErrorEntry<
                    TimePointField, MessageField, ErrorCodeField
                >
            >
    {
    public:
        SeparateFilesLogger(
            StringLike auto&& loggerName,
            ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
            const Queue::Scheme queueScheme,
            const std::size_t queueCapacity);
    public:
        static std::shared_ptr<SeparateFilesLogger> create(
            StringLike auto&& loggerName,
            ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
            const Queue::Scheme queueScheme = Queue::Scheme::Bound,
            const std::size_t queueCapacity = 1024);
    private:
        void createOutputs() &;
        void tune() &;
        void tuneInfoEntry() &;
        void tuneErrorEntry() &;
    private:
        std::shared_ptr<Output<>> console_;
        std::shared_ptr<Output<>> infoEntryFile_;
        std::shared_ptr<Output<>> errorEntryFile_;
        std::shared_ptr<Output<>> debug_;
    };
}

namespace Clg::Test
{
    SeparateFilesLogger::SeparateFilesLogger(
        StringLike auto&& loggerName,
        ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
        const Queue::Scheme queueScheme,
        const std::size_t queueCapacity) :

        Logger<
            InfoEntry<
                TimePointField, MessageField
            >,
            ErrorEntry<
                TimePointField, MessageField, ErrorCodeField
            >
        >{ std::forward<decltype(loggerName)>(loggerName),
           std::forward<decltype(exceptionQueue)>(exceptionQueue), queueScheme, queueCapacity }
    {
        createOutputs();
        tune();
    }

    std::shared_ptr<SeparateFilesLogger> SeparateFilesLogger::create(
        StringLike auto&& loggerName,
        ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
        const Queue::Scheme queueScheme,
        const std::size_t queueCapacity)
    {
        return std::make_shared<SeparateFilesLogger>(
            std::forward<decltype(loggerName)>(loggerName),
            std::forward<decltype(exceptionQueue)>(exceptionQueue),
            queueScheme, queueCapacity
        );
    }

    void SeparateFilesLogger::createOutputs() & {
        console_ = ConsoleStringOutput::create(
            ConsoleDesc{
                .consoleTitle{ L"SeparateFilesLogger" },
                .fontFaceName{ L"Cascadia Mono" }
            }
        );

        infoEntryFile_ = FileStringOutput::create("SeparateFilesLogger 1.txt",
            FileStringOutput::PathType::Relative);
        errorEntryFile_ = FileStringOutput::create("SeparateFilesLogger 2.txt",
            FileStringOutput::PathType::Relative);

        debug_ = DebugStringOutput::create();
    }

    void SeparateFilesLogger::tune() & {
        tuneInfoEntry();
        tuneErrorEntry();
    }

    void SeparateFilesLogger::tuneInfoEntry() & {
        const auto entry = static_cast<InfoEntry<TimePointField, MessageField>*>(this);

        entry->TimePointField::enable();
        entry->MessageField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });

        entry->OutputManager::outputs(infoEntryFile_, console_);
    }

    void SeparateFilesLogger::tuneErrorEntry() & {
        const auto entry = static_cast<ErrorEntry<TimePointField, MessageField, ErrorCodeField>*>(this);

        entry->TimePointField::enable();
        entry->MessageField::enable();
        entry->ErrorCodeField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });
        entry->ErrorCodeField::padding(Padding{ .breakAfter{ 1 } });

        entry->OutputManager::outputs(debug_, errorEntryFile_, console_);
    }
}