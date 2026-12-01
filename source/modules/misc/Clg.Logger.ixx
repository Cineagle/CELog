export module Clg.Logger;
export import Clg.Entry;
export import Clg.Queue;
export import Clg.Concepts;
export import Clg.Exception;
export import Clg.ExceptionQueue;
export import std;


export namespace Clg
{
    template <typename T>
    concept LoggerMixins =
        std::is_class_v<T> &&
        std::default_initializable<T> &&
        std::is_copy_constructible_v<T> &&
        std::derived_from<T, Entry>;


    template <LoggerMixins... Mixins>
    class Logger :
        public Mixins... 
    {
    public:
        using Scheme = Queue::Scheme;
    public:
        virtual ~Logger() = default;
    protected:
        Logger(
            StringLike auto&& loggerName, 
            ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue, 
            const Scheme queueScheme,
            const std::size_t queueCapacity
        );
    private:
        Logger() = delete;
        Logger(const Logger&) = delete;
        Logger& operator=(const Logger&) = delete;
        Logger(Logger&&) noexcept = delete;
        Logger& operator=(Logger&&) noexcept = delete;
    public:
        bool valid() const& noexcept;
        std::size_t capacity() const & noexcept;
        std::size_t occupancy() const & noexcept;
        std::thread::id threadID() const& noexcept;

        bool enqueue(std::unique_ptr<Entry>&& entry) &;
    public:
        const std::string loggerName;
    private:
        Queue queue;
    };
}

namespace Clg
{
    template <LoggerMixins... Mixins>
    Logger<Mixins...>::Logger(
        StringLike auto&& loggerName,
        ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
        const Scheme queueScheme, 
        const std::size_t queueCapacity) :

        loggerName{ std::forward<decltype(loggerName)>(loggerName) },
        queue{ std::forward<decltype(exceptionQueue)>(exceptionQueue), queueScheme, queueCapacity }
    {}

    template <LoggerMixins... Mixins>
    bool Logger<Mixins...>::valid() const& noexcept {
        return queue.valid();
    }

    template <LoggerMixins... Mixins>
    std::size_t Logger<Mixins...>::capacity() const & noexcept {
        return queue.capacity();
    }

    template <LoggerMixins... Mixins>
    std::size_t Logger<Mixins...>::occupancy() const & noexcept {
        return queue.occupancy();
    }

    template <LoggerMixins... Mixins>
    std::thread::id Logger<Mixins...>::threadID() const& noexcept {
        return queue.threadID();
    }

    template <LoggerMixins... Mixins>
    bool Logger<Mixins...>::enqueue(std::unique_ptr<Entry>&& entry) & {
        if (!entry) {
            throw Exception{ "`entry` is empty." };
        }
        return queue.enqueue(std::move(entry));
    }
}