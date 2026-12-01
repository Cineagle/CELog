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

        bool enqueue(std::unique_ptr<Entry>&& entry)&;
        void dequeue(const std::stop_token token)&;
    private:
        bool blockEnqueue()&;
        void resizeBuffer()&;
    private:
        const std::shared_ptr<ExceptionQueue> exceptionQueue;
        const Scheme scheme{ Scheme::Bound };

        alignas(std::hardware_destructive_interference_size)
            std::atomic<bool> hasException{};

        std::size_t bufferCapacity{};
        std::size_t mask{};
        std::vector<Slot> buffer;

        alignas(std::hardware_destructive_interference_size)
            std::atomic<std::size_t> queued{};

        alignas(std::hardware_destructive_interference_size)
            std::atomic<std::size_t> toDequeue{};

        alignas(std::hardware_destructive_interference_size)
            std::atomic<std::size_t> head{};

        alignas(std::hardware_destructive_interference_size)
        std::size_t tail{};

        alignas(std::hardware_destructive_interference_size)
            std::atomic<bool> enqueueWake{};

        alignas(std::hardware_destructive_interference_size)
            std::atomic<bool> dequeueWake{};

        alignas(std::hardware_destructive_interference_size)
            std::atomic<std::size_t> peakOccupancy{};

        alignas(std::hardware_destructive_interference_size)
            std::atomic<bool> blockStageOne{};

        alignas(std::hardware_destructive_interference_size)
            std::atomic<std::size_t> inEnqueue{};

        alignas(std::hardware_destructive_interference_size)
            std::atomic<bool> blockStageTwo{};

        std::jthread consumer;
        std::thread::id consumerThreadID;
    };

}

namespace Clg
{
    Queue::Queue(ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue, 
        const Scheme scheme, 
        const std::size_t capacity) :

        exceptionQueue{ std::forward<decltype(exceptionQueue)>(exceptionQueue) },
        scheme{ scheme },
        bufferCapacity{ std::bit_ceil(capacity) },
        mask{ std::bit_ceil(capacity) - 1 },
        buffer{ std::bit_ceil(capacity) }
    {
        if (!capacity) {
            throw Exception{ "queue capacity must be > 0." };
        }
        if (!exceptionQueue) {
            throw Exception{ "`exceptionQueue` is nullptr." };
        }

        consumer = std::jthread{ [this](const std::stop_token token) {
            dequeue(token); }
        };

        consumerThreadID = consumer.get_id();
    }

    Queue::~Queue() {
        consumer.request_stop();

        dequeueWake.store(true, std::memory_order_release);
        dequeueWake.notify_one();

        if (consumer.joinable()) {
            consumer.join();
        }
    }

    bool Queue::valid() const& noexcept {
        return !hasException.load(std::memory_order_acquire);
    }

    std::size_t Queue::capacity() const& noexcept {
        return bufferCapacity;
    }

    std::size_t Queue::occupancy() const& noexcept {
        return peakOccupancy.load(std::memory_order_acquire);
    }

    std::thread::id Queue::threadID() const& noexcept {
        return consumerThreadID;
    }

    bool Queue::enqueue(std::unique_ptr<Entry>&& entry)& {
        if (hasException.load(std::memory_order_acquire)) {
            return false;
        }
        
        if (scheme == Scheme::Unbound) {
            blockStageOne.wait(true, std::memory_order_acquire);
            inEnqueue.fetch_add(1, std::memory_order_acq_rel);
            blockStageTwo.wait(true, std::memory_order_acquire);
        }

        while (true) {
            auto count = queued.load(std::memory_order_acquire);
            if (count < bufferCapacity) {
                if (queued.compare_exchange_weak(count, count + 1, std::memory_order_acq_rel,
                    std::memory_order_acquire))
                {
                    if (scheme == Scheme::Unbound) {
                        const auto current = count + 1;
                        auto prev = peakOccupancy.load(std::memory_order_relaxed);
                        while (current > prev &&
                            !peakOccupancy.compare_exchange_weak(prev, current,
                                std::memory_order_acq_rel, std::memory_order_acquire))
                        {}
                    }

                    break;
                }
            }
            else {
                enqueueWake.wait(false, std::memory_order_relaxed);
                if (!(hasException.load(std::memory_order_acquire))) {
                    enqueueWake.store(false, std::memory_order_release);
                }
            }
        }

        const auto pos = head.fetch_add(1, std::memory_order_acq_rel) & mask;
        buffer[pos].entry = std::move(entry);
        buffer[pos].ready.store(true, std::memory_order_release);

        toDequeue.fetch_add(1, std::memory_order_acq_rel);
        dequeueWake.store(true, std::memory_order_release);
        dequeueWake.notify_one();

        if (scheme == Scheme::Unbound) {
            inEnqueue.fetch_sub(1, std::memory_order_acq_rel);
        }

        return true;
    }

    void Queue::dequeue(const std::stop_token token)& {
        try {
            while (true) {
                if (scheme == Scheme::Unbound &&
                    peakOccupancy.load(std::memory_order_relaxed) == bufferCapacity &&
                    blockEnqueue())
                {
                    resizeBuffer();
                }

                if (toDequeue.load(std::memory_order_acquire)) {
                    const auto pos = tail & mask;

                    if (buffer[pos].ready.load(std::memory_order_acquire)) {
                        buffer[pos].entry->expose();
                        buffer[pos].ready.store(false, std::memory_order_release);
                        ++tail;

                        toDequeue.fetch_sub(1, std::memory_order_acq_rel);
                        queued.fetch_sub(1, std::memory_order_acq_rel);

                        enqueueWake.store(true, std::memory_order_release);
                        enqueueWake.notify_all();
                    }
                }
                else {
                    if (token.stop_requested() &&
                        !toDequeue.load(std::memory_order_acquire))
                    {
                        break;
                    }

                    dequeueWake.wait(false, std::memory_order_acquire);
                    dequeueWake.store(false, std::memory_order_release);
                }
            }
        }
        catch (...) {
            try {
                exceptionQueue->push(std::current_exception(), consumerThreadID);
            }
            catch (...)
            {}

            hasException.store(true, std::memory_order_release);
            enqueueWake.store(true, std::memory_order_release);
            enqueueWake.notify_all();
        }
    }

    bool Queue::blockEnqueue()& {
        if (!blockStageOne.load(std::memory_order_acquire)) {
            blockStageOne.store(true, std::memory_order_release);
            blockStageTwo.store(true, std::memory_order_release);
        }

        if (inEnqueue.load(std::memory_order_acquire)) {
            blockStageTwo.store(false, std::memory_order_release);
            blockStageTwo.notify_all();
            return false;
        }
        return true;
    }

    void Queue::resizeBuffer()& {
        const auto size = bufferCapacity * 2;
        std::vector<Slot> newBuffer(size);

        const auto count = head.load(std::memory_order_relaxed) - tail;
        for (std::size_t i{}; i < count; ++i) {
            const auto j = (tail + i) & mask;

            newBuffer[i].entry = std::move(buffer[j].entry);
            newBuffer[i].ready.store(buffer[j].ready.load(std::memory_order_relaxed),
                std::memory_order_relaxed);
        }

        buffer = std::move(newBuffer);
        bufferCapacity = size;
        mask = size - 1;
        tail = 0;
        head.store(count, std::memory_order_relaxed);

        blockStageOne.store(false, std::memory_order_release);
        blockStageTwo.store(false, std::memory_order_release);
        blockStageOne.notify_all();
        blockStageTwo.notify_all();
    }
}