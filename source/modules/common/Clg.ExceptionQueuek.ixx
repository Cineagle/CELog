export module Clg.ExceptionQueue;
export import std;


export namespace Clg
{
    template<typename T>
    concept ExceptionPtrLike =
        std::same_as<std::remove_cvref_t<T>, std::exception_ptr>;


    class ExceptionQueue  final {
    public:
        ExceptionQueue() = default;
        ~ExceptionQueue() = default;
    private:
        ExceptionQueue(const ExceptionQueue&) = delete;
        ExceptionQueue& operator=(const ExceptionQueue&) = delete;
        ExceptionQueue(ExceptionQueue&&) noexcept = delete;
        ExceptionQueue& operator=(ExceptionQueue&&) noexcept = delete;
    public:
        static std::shared_ptr<ExceptionQueue> create();

        void push(ExceptionPtrLike auto&& ex, std::thread::id threadID)&;
        std::optional<std::pair<std::exception_ptr, std::thread::id>> pop()&;
        bool empty() & noexcept;
    private:
        std::queue<std::pair<std::exception_ptr, std::thread::id>> queue_;
        std::mutex mutex_;
    };
}

namespace Clg
{
    std::shared_ptr<ExceptionQueue> ExceptionQueue::create() {
        return std::make_shared<ExceptionQueue>();
    }

    void ExceptionQueue::push(ExceptionPtrLike auto&& ex, std::thread::id threadID)& {
        const std::lock_guard lock{ mutex_ };
        queue_.emplace(std::forward<decltype(ex)>(ex), threadID);
    }

    std::optional<std::pair<std::exception_ptr, std::thread::id>> ExceptionQueue::pop()& {
        const std::lock_guard lock{ mutex_ };

        if (queue_.empty()) {
            return {};
        }

        const auto item = std::move(queue_.front());
        queue_.pop();
        return item;
    }

    bool ExceptionQueue::empty() & noexcept {
        const std::lock_guard lock{ mutex_ };
        return queue_.empty();
    }
}