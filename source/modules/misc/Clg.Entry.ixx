export module Clg.Entry;
export import std;


export namespace Clg
{
    class Entry {
    public:
        enum class Scheme { Queue, Direct };
    public:
        Entry(const Entry& other);

        Entry() = default;
        virtual ~Entry() = default;
    private:
        Entry& operator=(const Entry&) = delete;
        Entry(Entry&&) noexcept = delete;
        Entry& operator=(Entry&&) noexcept = delete;
    public:
        void scheme(const Scheme scheme);
        virtual void expose() & = 0;
    protected:
        std::atomic<Scheme> outputScheme_{ Scheme::Queue };
    };
}

namespace Clg
{
    Entry::Entry(const Entry& other) {
        outputScheme_.store(other.outputScheme_.load(std::memory_order_relaxed),
            std::memory_order_relaxed);
    }

    void Entry::scheme(const Scheme scheme) {
        outputScheme_.store(scheme, std::memory_order_relaxed);
    }
}