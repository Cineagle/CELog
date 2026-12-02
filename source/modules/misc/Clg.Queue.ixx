export module Clg.Queue;
export import Clg.Entry;
export import Clg.Concepts;
export import Clg.Exception;
export import Clg.ExceptionQueue;
export import std;


export namespace Clg
{
    class Queue final {
    public:
        enum class Scheme { Bound, Unbound };
    private:
        class Slot {
        public:
            std::unique_ptr<Entry> entry;
            std::atomic<bool> ready{};
        };
    public:
        Queue(ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
            const Scheme scheme,
            const std::size_t capacity
        );
        ~Queue();
    private:
        Queue() = delete;
        Queue(const Queue&) = delete;
        Queue& operator=(const Queue&) = delete;
        Queue(Queue&&) noexcept = delete;
        Queue& operator=(Queue&&) noexcept = delete;
    public:
        bool valid() const& noexcept;
        std::size_t capacity() const& noexcept;
        std::size_t occupancy() const& noexcept;
        std::thread::id threadID() const& noexcept;

        Status enqueue(std::unique_ptr<Entry>&& entry)&;
        void dequeue(const std::stop_token token)&;
    private:
        bool blockEnqueue()&;
        void resizeBuffer()&;
    private:
        const std::shared_ptr<ExceptionQueue> exceptionQueue_;
        const Scheme scheme_{ Scheme::Bound };

        alignas(std::hardware_destructive_interference_size)
            std::atomic<bool> hasException_{};

        std::size_t bufferCapacity_{};
        std::size_t mask_{};
        std::vector<Slot> buffer_;

        alignas(std::hardware_destructive_interference_size)
            std::atomic<std::size_t> queued_{};

        alignas(std::hardware_destructive_interference_size)
            std::atomic<std::size_t> toDequeue_{};

        alignas(std::hardware_destructive_interference_size)
            std::atomic<std::size_t> head_{};

        alignas(std::hardware_destructive_interference_size)
            std::size_t tail_{};

        alignas(std::hardware_destructive_interference_size)
            std::atomic<bool> enqueueWake_{};

        alignas(std::hardware_destructive_interference_size)
            std::atomic<bool> dequeueWake_{};

        alignas(std::hardware_destructive_interference_size)
            std::atomic<std::size_t> peakOccupancy_{};

        alignas(std::hardware_destructive_interference_size)
            std::atomic<bool> blockStageOne_{};

        alignas(std::hardware_destructive_interference_size)
            std::atomic<std::size_t> inEnqueue_{};

        alignas(std::hardware_destructive_interference_size)
            std::atomic<bool> blockStageTwo_{};

        std::jthread consumer_;
        std::thread::id consumerThreadID_;
    };

}

namespace Clg
{
    Queue::Queue(ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
        const Scheme scheme,
        const std::size_t capacity) :

        exceptionQueue_{ std::forward<decltype(exceptionQueue)>(exceptionQueue) },
        scheme_{ scheme },
        bufferCapacity_{ std::bit_ceil(capacity) },
        mask_{ std::bit_ceil(capacity) - 1 },
        buffer_{ std::bit_ceil(capacity) }
    {
        if (!capacity) {
            Exception{ 
                "queue capacity must be > 0.",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }
        if (!exceptionQueue) {
            Exception{
                "`exceptionQueue` is nullptr.",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }

        consumer_ = std::jthread{ [this](const std::stop_token token) {
            dequeue(token); }
        };

        consumerThreadID_ = consumer_.get_id();
    }

    Queue::~Queue() {
        consumer_.request_stop();

        dequeueWake_.store(true, std::memory_order_release);
        dequeueWake_.notify_one();

        if (consumer_.joinable()) {
            consumer_.join();
        }
    }

    bool Queue::valid() const& noexcept {
        return !hasException_.load(std::memory_order_acquire);
    }

    std::size_t Queue::capacity() const& noexcept {
        return bufferCapacity_;
    }

    std::size_t Queue::occupancy() const& noexcept {
        return peakOccupancy_.load(std::memory_order_acquire);
    }

    std::thread::id Queue::threadID() const& noexcept {
        return consumerThreadID_;
    }

    Status Queue::enqueue(std::unique_ptr<Entry>&& entry)& {
        if (hasException_.load(std::memory_order_acquire)) {
            return Status::Error;
        }

        if (scheme_ == Scheme::Unbound) {
            blockStageOne_.wait(true, std::memory_order_acquire);
            inEnqueue_.fetch_add(1, std::memory_order_acq_rel);
            blockStageTwo_.wait(true, std::memory_order_acquire);
        }

        while (true) {
            auto count = queued_.load(std::memory_order_acquire);
            if (count < bufferCapacity_) {
                if (queued_.compare_exchange_weak(count, count + 1, std::memory_order_acq_rel,
                    std::memory_order_acquire))
                {
                    if (scheme_ == Scheme::Unbound) {
                        const auto current = count + 1;
                        auto prev = peakOccupancy_.load(std::memory_order_relaxed);
                        while (current > prev &&
                            !peakOccupancy_.compare_exchange_weak(prev, current,
                                std::memory_order_acq_rel, std::memory_order_acquire))
                        {}
                    }

                    break;
                }
            }
            else {
                enqueueWake_.wait(false, std::memory_order_relaxed);
                if (!(hasException_.load(std::memory_order_acquire))) {
                    enqueueWake_.store(false, std::memory_order_release);
                }
            }
        }

        const auto pos = head_.fetch_add(1, std::memory_order_acq_rel) & mask_;
        buffer_[pos].entry = std::move(entry);
        buffer_[pos].ready.store(true, std::memory_order_release);

        toDequeue_.fetch_add(1, std::memory_order_acq_rel);
        dequeueWake_.store(true, std::memory_order_release);
        dequeueWake_.notify_one();

        if (scheme_ == Scheme::Unbound) {
            inEnqueue_.fetch_sub(1, std::memory_order_acq_rel);
        }

        return Status::Success;
    }

    void Queue::dequeue(const std::stop_token token)& {
        try {
            while (true) {
                if (scheme_ == Scheme::Unbound &&
                    peakOccupancy_.load(std::memory_order_relaxed) == bufferCapacity_ &&
                    blockEnqueue())
                {
                    resizeBuffer();
                }

                if (toDequeue_.load(std::memory_order_acquire)) {
                    const auto pos = tail_ & mask_;

                    if (buffer_[pos].ready.load(std::memory_order_acquire)) {
                        buffer_[pos].entry->expose();
                        buffer_[pos].ready.store(false, std::memory_order_release);
                        ++tail_;

                        toDequeue_.fetch_sub(1, std::memory_order_acq_rel);
                        queued_.fetch_sub(1, std::memory_order_acq_rel);

                        enqueueWake_.store(true, std::memory_order_release);
                        enqueueWake_.notify_all();
                    }
                }
                else {
                    if (token.stop_requested() &&
                        !toDequeue_.load(std::memory_order_acquire))
                    {
                        break;
                    }

                    dequeueWake_.wait(false, std::memory_order_acquire);
                    dequeueWake_.store(false, std::memory_order_release);
                }
            }
        }
        catch (...) {
            try {
                exceptionQueue_->push(std::current_exception(), consumerThreadID_);
            }
            catch (...)
            {}

            hasException_.store(true, std::memory_order_release);
            enqueueWake_.store(true, std::memory_order_release);
            enqueueWake_.notify_all();
        }
    }

    bool Queue::blockEnqueue()& {
        if (!blockStageOne_.load(std::memory_order_acquire)) {
            blockStageOne_.store(true, std::memory_order_release);
            blockStageTwo_.store(true, std::memory_order_release);
        }

        if (inEnqueue_.load(std::memory_order_acquire)) {
            blockStageTwo_.store(false, std::memory_order_release);
            blockStageTwo_.notify_all();
            return false;
        }
        return true;
    }

    void Queue::resizeBuffer()& {
        const auto size = bufferCapacity_ * 2;
        std::vector<Slot> newBuffer(size);

        const auto count = head_.load(std::memory_order_relaxed) - tail_;
        for (std::size_t i{}; i < count; ++i) {
            const auto j = (tail_ + i) & mask_;

            newBuffer[i].entry = std::move(buffer_[j].entry);
            newBuffer[i].ready.store(buffer_[j].ready.load(std::memory_order_relaxed),
                std::memory_order_relaxed);
        }

        buffer_ = std::move(newBuffer);
        bufferCapacity_ = size;
        mask_ = size - 1;
        tail_ = 0;
        head_.store(count, std::memory_order_relaxed);

        blockStageOne_.store(false, std::memory_order_release);
        blockStageTwo_.store(false, std::memory_order_release);
        blockStageOne_.notify_all();
        blockStageTwo_.notify_all();
    }
}