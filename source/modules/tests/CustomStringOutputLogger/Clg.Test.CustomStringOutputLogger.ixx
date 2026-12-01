export module Clg.Test.CustomStringOutputLogger;
export import Clg.Logger;

export import Clg.InfoEntry;
export import Clg.ErrorEntry;

export import Clg.TimePointField;
export import Clg.MessageField;
export import Clg.ErrorCodeField;

export import Clg.FileStringOutput;
export import Clg.ConsoleStringOutput;
export import Clg.DebugStringOutput;
export import Clg.Test.WindowsEventOutput;

export import std;


export namespace Clg::Test
{
    class CustomStringOutputLogger :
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
        CustomStringOutputLogger(
            StringLike auto&& loggerName,
            ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
            const Queue::Scheme queueScheme,
            const std::size_t queueCapacity);
    public:
        static std::shared_ptr<CustomStringOutputLogger> create(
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
        std::shared_ptr<Output<>> file_;
        std::shared_ptr<Output<>> debug_;
        std::shared_ptr<Output<>> windowsEvent_;
    };
}

namespace Clg::Test
{
    CustomStringOutputLogger::CustomStringOutputLogger(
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

    std::shared_ptr<CustomStringOutputLogger> CustomStringOutputLogger::create(
        StringLike auto&& loggerName, 
        ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
        const Queue::Scheme queueScheme,
        const std::size_t queueCapacity)
    {
        return std::make_shared<CustomStringOutputLogger>(
            std::forward<decltype(loggerName)>(loggerName),
            std::forward<decltype(exceptionQueue)>(exceptionQueue),
            queueScheme, queueCapacity
        );
    }

    void CustomStringOutputLogger::createOutputs() & {
        console_ = ConsoleStringOutput::create(
            ConsoleDesc{
                .consoleTitle{ L"CustomStringOutputLogger" },
                .fontFaceName{ L"Cascadia Mono" }
            }
        );

        file_ = FileStringOutput::create("CustomStringOutputLogger.txt",
            FileStringOutput::PathType::Relative);

        debug_ = DebugStringOutput::create();

        windowsEvent_ = Test::WindowsEventOutput::create();
    }

    void CustomStringOutputLogger::tune() & {
        tuneInfoEntry();
        tuneErrorEntry();
    }

    void CustomStringOutputLogger::tuneInfoEntry() & {
        const auto entry = static_cast<InfoEntry<TimePointField, MessageField>*>(this);

        entry->TimePointField::enable();
        entry->MessageField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });

        entry->OutputManager::outputs(file_, console_, windowsEvent_);
    }

    void CustomStringOutputLogger::tuneErrorEntry() & {
        const auto entry = static_cast<ErrorEntry<TimePointField, MessageField, ErrorCodeField>*>(this);

        entry->TimePointField::enable();
        entry->MessageField::enable();
        entry->ErrorCodeField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });
        entry->ErrorCodeField::padding(Padding{ .breakAfter{ 1 } });

        entry->OutputManager::outputs(debug_, file_, console_, windowsEvent_);
    }
}