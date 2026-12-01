export module Clg.Test.OtherLogger;
export import Clg.Logger;

export import Clg.InfoEntry;

export import Clg.TimePointField;
export import Clg.MessageField;
export import Clg.LoggerNameField;

export import Clg.FileStringOutput;

export import std;


export namespace Clg::Test
{
    class OtherLogger :
        public
            Logger<
                InfoEntry<
                    TimePointField, LoggerNameField, MessageField
                >
            >
    {
    public:
        using Info = InfoEntry<
            TimePointField, LoggerNameField, MessageField
        >;
    public:
        OtherLogger(
            StringLike auto&& loggerName,
            ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
            const Queue::Scheme queueScheme,
            const std::size_t queueCapacity);
    public:
        static std::shared_ptr<OtherLogger> create(
            StringLike auto&& loggerName,
            ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
            const Queue::Scheme queueScheme = Queue::Scheme::Bound,
            const std::size_t queueCapacity = 1024);
    private:
        void createOutput() &;
        void tune() &;
        void tuneInfoEntry() &;
    private:
        std::shared_ptr<Output<>> file_;
    };
}

namespace Clg::Test
{
    OtherLogger::OtherLogger(
        StringLike auto&& loggerName,
        ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
        const Queue::Scheme queueScheme,
        const std::size_t queueCapacity) :

        Logger<
            InfoEntry<
                TimePointField, LoggerNameField, MessageField
            >
        >{ std::forward<decltype(loggerName)>(loggerName),
           std::forward<decltype(exceptionQueue)>(exceptionQueue), queueScheme, queueCapacity }
    {
        createOutput();
        tune();
    }

    std::shared_ptr<OtherLogger> OtherLogger::create(
        StringLike auto&& loggerName, 
        ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
        const Queue::Scheme queueScheme,
        const std::size_t queueCapacity)
    {
        return std::make_shared<OtherLogger>(
            std::forward<decltype(loggerName)>(loggerName),
            std::forward<decltype(exceptionQueue)>(exceptionQueue),
            queueScheme, queueCapacity
        );
    }

    void OtherLogger::createOutput() & {
        file_ = FileStringOutput::create("OtherLogger.txt",
            FileStringOutput::PathType::Relative);
    }

    void OtherLogger::tune() & {
        tuneInfoEntry();
    }

    void OtherLogger::tuneInfoEntry() & {
        const auto entry = static_cast<InfoEntry<TimePointField, LoggerNameField,
            MessageField>*>(this);

        entry->TimePointField::enable();
        entry->LoggerNameField::enable();
        entry->MessageField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->LoggerNameField::padding(Padding{ .spaceAfter{ 2 } });
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });

        entry->OutputManager::outputs(file_);
    }
}