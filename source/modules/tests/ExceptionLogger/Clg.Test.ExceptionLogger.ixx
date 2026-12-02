export module Clg.Test.ExceptionLogger;
export import Clg.Logger;

export import Clg.InfoEntry;
export import Clg.ErrorEntry;
export import Clg.Test.CriticalEntry;

export import Clg.TimePointField;
export import Clg.MessageField;
export import Clg.ErrorCodeField;

export import Clg.FileStringOutput;
export import Clg.ConsoleStringOutput;
export import Clg.DebugStringOutput;

export import std;


export namespace Clg::Test
{
    class ExceptionLogger :
        public
            Logger<
                InfoEntry<
                    TimePointField, MessageField
                >,
                ErrorEntry<
                    TimePointField, MessageField, ErrorCodeField
                >,
                CriticalEntry<
                    TimePointField, MessageField
                >
            >
    {
    public:
        ExceptionLogger(
            StringLike auto&& loggerName,
            ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
            const Queue::Scheme queueScheme,
            const std::size_t queueCapacity);
    public:
        static std::shared_ptr<ExceptionLogger> create(
            StringLike auto&& loggerName,
            ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
            const Queue::Scheme queueScheme = Queue::Scheme::Bound,
            const std::size_t queueCapacity = 1024);
    private:
        void createOutputs()&;
        void tune()&;
        void tuneInfoEntry()&;
        void tuneErrorEntry()&;
        void tuneCriticalEntry()&;
    private:
        std::shared_ptr<Output<>> console_;
        std::shared_ptr<Output<>> file_;
        std::shared_ptr<Output<>> debug_;
    };
}

namespace Clg::Test
{
    ExceptionLogger::ExceptionLogger(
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
            >,
            CriticalEntry<
                TimePointField, MessageField
            >
        >{ std::forward<decltype(loggerName)>(loggerName),
           std::forward<decltype(exceptionQueue)>(exceptionQueue), queueScheme, queueCapacity }
    {
        createOutputs();
        tune();
    }

    std::shared_ptr<ExceptionLogger> ExceptionLogger::create(
        StringLike auto&& loggerName,
        ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
        const Queue::Scheme queueScheme,
        const std::size_t queueCapacity)
    {
        return std::make_shared<ExceptionLogger>(
            std::forward<decltype(loggerName)>(loggerName),
            std::forward<decltype(exceptionQueue)>(exceptionQueue),
            queueScheme, queueCapacity
        );
    }

    void ExceptionLogger::createOutputs()& {
        console_ = ConsoleStringOutput::create(
            ConsoleDesc{
                .consoleTitle{ L"ExceptionLogger" },
                .fontFaceName{ L"Cascadia Mono" },
                .vtEnabled{ true }
            }
        );

        file_ = FileStringOutput::create("ExceptionLogger.txt",
            FileStringOutput::PathType::Relative);

        debug_ = DebugStringOutput::create();
    }

    void ExceptionLogger::tune()& {
        tuneInfoEntry();
        tuneErrorEntry();
        tuneCriticalEntry();
    }

    void ExceptionLogger::tuneInfoEntry()& {
        const auto entry = static_cast<InfoEntry<TimePointField, MessageField>*>(this);

        entry->TimePointField::enable();
        entry->MessageField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });

        entry->OutputManager::outputs(file_, console_);
    }

    void ExceptionLogger::tuneErrorEntry()& {
        const auto entry = static_cast<ErrorEntry<TimePointField, MessageField, ErrorCodeField>*>(this);

        entry->TimePointField::enable();
        entry->MessageField::enable();
        entry->ErrorCodeField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });
        entry->ErrorCodeField::padding(Padding{ .breakAfter{ 1 } });

        entry->OutputManager::outputs(debug_, file_, console_);
    }

    void ExceptionLogger::tuneCriticalEntry()& {
        const auto entry = static_cast<CriticalEntry<TimePointField, MessageField>*>(this);

        entry->TimePointField::enable();
        entry->MessageField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });

        {
            const auto field = static_cast<TimePointField*>(entry);
            const auto vtSequence = static_cast<VTSequence*>(field);
            vtSequence->enable();
        }
        {
            const auto field = static_cast<MessageField*>(entry);
            const auto vtSequence = static_cast<VTSequence*>(field);
            vtSequence->enable();
        }

        entry->OutputManager::outputs(file_, console_);
    }
}