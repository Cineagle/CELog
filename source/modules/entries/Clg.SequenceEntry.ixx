export module Clg.SequenceEntry;
export import Clg.Entry;
export import Clg.OutputManager;
export import Clg.Concepts;
export import Clg.Format;
export import Clg.StringOutputFormat;
export import Clg.VTSequence;
export import Clg.TypePrepare;
export import Clg.LoggerNamePrepare;
export import Clg.MessagePrepare;
export import Clg.LocationPrepare;
export import std;


export namespace Clg
{
    template <typename T>
    concept SequenceEntryMixins =
        std::is_class_v<T> &&
        std::default_initializable<T> &&
        std::is_copy_constructible_v<T>;


    template <SequenceEntryMixins... Mixins>
    class SequenceEntry :
        public Entry,
        public OutputManager<>,
        public Mixins...
    {
    public:
        SequenceEntry();

        SequenceEntry(const SequenceEntry&) = default;
        virtual ~SequenceEntry() override = default;
    private:
        SequenceEntry& operator=(const SequenceEntry&) = delete;
        SequenceEntry(SequenceEntry&&) noexcept = delete;
        SequenceEntry& operator=(SequenceEntry&&) noexcept = delete;
    public:
        Status sequence(
            this auto& self,
            const std::size_t count,
            StringLike auto&& message,
            const std::source_location location = std::source_location::current());

        Status sequence(
            this auto& self,
            const std::size_t count, Format format,
            const std::source_location location = std::source_location::current());

        Status sequence(
            this auto& self,
            const std::size_t count,
            const char symbol,
            const std::source_location location = std::source_location::current());
    private:
        auto prepare(
            this auto& self,
            const std::size_t count,
            StringLike auto&& message,
            const std::source_location& location);

        Status deliver(this auto& self, std::unique_ptr<SequenceEntry<Mixins...>>&& entry);
        static std::string buildSequence(const std::size_t count, const std::string_view view);
        virtual void expose() & override;
        auto format()&;
    private:
        static constexpr VTStyle style_{
            .fgColor{
                .red{ 200 },
                .green{ 200 },
                .blue{ 200 }
            },
            .bgColor{
                .red{ 12 },
                .green{ 12 },
                .blue{ 12 }
            }
        };
        static constexpr std::string_view type_{ "Sequence" };
        std::string vtBegin_;
    };
}

namespace Clg
{
    template <SequenceEntryMixins... Mixins>
    SequenceEntry<Mixins...>::SequenceEntry() {
        vtBegin_ = VTSequence::formVTBegin(style_);
    }

    template <SequenceEntryMixins... Mixins>
    Status SequenceEntry<Mixins...>::sequence(
        this auto& self,
        const std::size_t count,
        StringLike auto&& message,
        const std::source_location location)
    {
        if constexpr (std::is_pointer_v<std::remove_cvref_t<decltype(message)>>) {
            if (!message) {
                return Status::InvalidArg;
            }
        }

        auto entry = self.SequenceEntry<Mixins...>::prepare(
            count, 
            std::forward<decltype(message)>(message), 
            location);

        return self.SequenceEntry<Mixins...>::deliver(std::move(entry));
    }

    template <SequenceEntryMixins... Mixins>
    Status SequenceEntry<Mixins...>::sequence(
        this auto& self,
        const std::size_t count,
        Format format,
        const std::source_location location)
    {
        return self.SequenceEntry<Mixins...>::sequence(count, format.text, location);
    }

    template <SequenceEntryMixins... Mixins>
    Status SequenceEntry<Mixins...>::sequence(
        this auto& self,
        const std::size_t count,
        const char symbol,
        const std::source_location location)
    {
        return self.SequenceEntry<Mixins...>::sequence(count, std::string{ symbol }, location);
    }

    template <SequenceEntryMixins... Mixins>
    auto SequenceEntry<Mixins...>::prepare(
        this auto& self,
        const std::size_t count,
        StringLike auto&& message,
        const std::source_location& location)
    {
        const auto repeated = self.SequenceEntry<Mixins...>::buildSequence(
            count, std::string_view{ message });

        auto entry = std::make_unique<SequenceEntry<Mixins...>>(self);

        const auto unpacker = [&]<typename T>() {
            if (entry->T::enabled_.load(std::memory_order_relaxed)) {
                entry->T::prepare(
                    TypePrepare{ type_ },
                    LoggerNamePrepare{ self.loggerName },
                    MessagePrepare{ repeated },
                    LocationPrepare{ location }
                );
            }
        };

        ((unpacker.operator()<Mixins>()), ...);

        return entry;
    }

    template <SequenceEntryMixins... Mixins>
    Status SequenceEntry<Mixins...>::deliver(
        this auto& self,
        std::unique_ptr<SequenceEntry<Mixins...>>&& entry)
    {
        if (entry->Entry::outputScheme_.load(std::memory_order_relaxed) == Scheme::Queue) {
            return self.enqueue(std::move(entry));
        }

        entry->expose();
        return Status::Success;
    }

    template <SequenceEntryMixins... Mixins>
    std::string SequenceEntry<Mixins...>::buildSequence(const std::size_t count,
        const std::string_view view)
    {
        std::string result;

        result.resize_and_overwrite(view.size() * count, [&](char* data, const size_t size) -> size_t {
            auto ptr = data;
            for (size_t i{}; i < count; ++i) {
                ptr = std::copy(view.begin(), view.end(), ptr);
            }
            return size;
            });

        return result;
    }

    template <SequenceEntryMixins... Mixins>
    void SequenceEntry<Mixins...>::expose()& {
        this->OutputManager::output(format());
    }

    template <SequenceEntryMixins... Mixins>
    auto SequenceEntry<Mixins...>::format()& {
        std::vector<StringOutputFormat> formatted;

        const auto unpacker = [&]<typename T>() {
            if (this->T::enabled_.load(std::memory_order_relaxed)) {

                static_assert(
                    std::same_as<
                    std::remove_cvref_t<decltype(this->T::format(std::declval<std::string_view>()))>,
                    StringOutputFormat>,
                    "`format` return type mismatch."
                    );

                auto item = this->T::format(vtBegin_);
                item.type.emplace(type_);
                item.style.emplace(style_);

                formatted.push_back(std::move(item));
            }
        };

        ((unpacker.operator()<Mixins>()), ...);

        return formatted;
    }
}