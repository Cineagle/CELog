export module Clg.Test.ValueEntry;
export import Clg.Entry;
export import Clg.OutputManager;
export import Clg.Exception;
export import std;


export namespace Clg::Test
{
    class ValueEntry :
        public Entry,
        public OutputManager<std::vector<std::byte>>
    {
    public:
        ValueEntry() = default;

        ValueEntry(const ValueEntry&) = default;
        virtual ~ValueEntry() override = default;
    private:
        ValueEntry& operator=(const ValueEntry&) = delete;
        ValueEntry(ValueEntry&&) noexcept = delete;
        ValueEntry& operator=(ValueEntry&&) noexcept = delete;
    public:
        template <typename T>
        Status value(this auto& self, const void* address);
    private:
        template <typename T>
        auto prepare(this auto& self, const void* address);
        Status deliver(this auto& self, std::unique_ptr<ValueEntry>&& entry);
        virtual void expose() & override;
    private:
        std::vector<std::byte> bytes_;
    };
}

namespace Clg::Test
{
    template <typename T>
    Status ValueEntry::value(this auto& self, const void* address) {
        if (!address) {
            return Status::InvalidArg;
        }

        auto entry = self.ValueEntry::prepare<T>(address);
        return self.ValueEntry::deliver(std::move(entry));
    }

    template <typename T>
    auto ValueEntry::prepare(this auto& self, const void* address) {
        auto entry = std::make_unique<ValueEntry>(self);
        entry->bytes_.resize(sizeof(T));
        std::memcpy(entry->bytes_.data(), address, sizeof(T));

        return entry;
    }

    Status ValueEntry::deliver(this auto& self, std::unique_ptr<ValueEntry>&& entry) {
        if (entry->Entry::outputScheme_.load(std::memory_order_relaxed) == Scheme::Queue) {
            return self.enqueue(std::move(entry));
        }

        entry->expose();
        return Status::Success;
    }

    void ValueEntry::expose() & {
        this->OutputManager::output(bytes_);
    }
}