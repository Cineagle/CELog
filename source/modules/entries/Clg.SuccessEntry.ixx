export module Clg.SuccessEntry;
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
    concept SuccessEntryMixins =
        std::is_class_v<T> &&
        std::default_initializable<T> &&
        std::is_copy_constructible_v<T>;


    template <SuccessEntryMixins... Mixins>
    class SuccessEntry :
        public Entry,
        public OutputManager<>,
        public Mixins...
    {
    public:
        SuccessEntry();

        SuccessEntry(const SuccessEntry&) = default;
        virtual ~SuccessEntry() override = default;
    private:
        SuccessEntry& operator=(const SuccessEntry&) = delete;
        SuccessEntry(SuccessEntry&&) noexcept = delete;
        SuccessEntry& operator=(SuccessEntry&&) noexcept = delete;
    public:
        Status success(
            this auto& self,
            StringLike auto&& message,
            const std::source_location location = std::source_location::current());

        Status success(
            this auto& self,
            Format format,
            const std::source_location location = std::source_location::current());
    private:
        auto prepare(this auto& self, StringLike auto&& message, const std::source_location& location);
        Status deliver(this auto& self, std::unique_ptr<SuccessEntry<Mixins...>>&& entry);
        virtual void expose() & override;
        auto format()&;
    private:
        static constexpr VTStyle style_{
            .fgColor{
                .red{ 150 },
                .green{ 255 },
                .blue{ 150 }
            },
            .bgColor{
                .red{ 12 },
                .green{ 12 },
                .blue{ 12 }
            }
        };
        static constexpr std::string_view type_{ "Success" };
        std::string vtBegin_;
    };
}

namespace Clg
{
    template <SuccessEntryMixins... Mixins>
    SuccessEntry<Mixins...>::SuccessEntry() {
        vtBegin_ = VTSequence::formVTBegin(style_);
    }

    template <SuccessEntryMixins... Mixins>
    Status SuccessEntry<Mixins...>::success(
        this auto& self,
        StringLike auto&& message,
        const std::source_location location)
    {
        if constexpr (std::is_pointer_v<std::remove_cvref_t<decltype(message)>>) {
            if (!message) {
                return Status::InvalidArg;
            }
        }

        auto entry = self.SuccessEntry<Mixins...>::prepare(
            std::forward<decltype(message)>(message),
            location);

        return self.SuccessEntry<Mixins...>::deliver(std::move(entry));
    }

    template <SuccessEntryMixins... Mixins>
    Status SuccessEntry<Mixins...>::success(
        this auto& self,
        Format format,
        const std::source_location location)
    {
        return self.SuccessEntry<Mixins...>::success(format.text, location);
    }

    template <SuccessEntryMixins... Mixins>
    auto SuccessEntry<Mixins...>::prepare(
        this auto& self,
        StringLike auto&& message,
        const std::source_location& location)
    {
        auto entry = std::make_unique<SuccessEntry<Mixins...>>(self);

        const auto unpacker = [&]<typename T>() {
            if (entry->T::enabled_.load(std::memory_order_relaxed)) {
                entry->T::prepare(
                    TypePrepare{ type_ },
                    LoggerNamePrepare{ self.loggerName },
                    MessagePrepare{ message },
                    LocationPrepare{ location }
                );
            }
        };

        ((unpacker.operator()<Mixins>()), ...);

        return entry;
    }

    template <SuccessEntryMixins... Mixins>
    Status SuccessEntry<Mixins...>::deliver(this auto& self,
        std::unique_ptr<SuccessEntry<Mixins...>>&& entry)
    {
        if (entry->Entry::outputScheme_.load(std::memory_order_relaxed) == Scheme::Queue) {
            return self.enqueue(std::move(entry));
        }

        entry->expose();
        return Status::Success;
    }

    template <SuccessEntryMixins... Mixins>
    void SuccessEntry<Mixins...>::expose()& {
        this->OutputManager::output(format());
    }

    template <SuccessEntryMixins... Mixins>
    auto SuccessEntry<Mixins...>::format()& {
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