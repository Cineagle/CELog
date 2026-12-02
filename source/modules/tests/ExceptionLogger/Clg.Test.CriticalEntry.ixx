export module Clg.Test.CriticalEntry;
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


export namespace Clg::Test
{
    template <typename T>
    concept CriticalEntryMixins =
        std::is_class_v<T> &&
        std::default_initializable<T> &&
        std::is_copy_constructible_v<T>;


    template <CriticalEntryMixins... Mixins>
    class CriticalEntry :
        public Entry,
        public OutputManager<>,
        public Mixins...
    {
    public:
        CriticalEntry();

        CriticalEntry(const CriticalEntry&) = default;
        virtual ~CriticalEntry() override = default;
    private:
        CriticalEntry& operator=(const CriticalEntry&) = delete;
        CriticalEntry(CriticalEntry&&) noexcept = delete;
        CriticalEntry& operator=(CriticalEntry&&) noexcept = delete;
    public:
        Status critical(
            this auto& self,
            StringLike auto&& message,
            const std::source_location location = std::source_location::current());

        Status critical(
            this auto& self,
            Format format,
            const std::source_location location = std::source_location::current());
    private:
        auto prepare(this auto& self, StringLike auto&& message, const std::source_location& location);
        Status deliver(this auto& self, std::unique_ptr<CriticalEntry<Mixins...>>&& entry);
        virtual void expose() & override;
        auto format() &;
    private:
        static constexpr VTStyle style_{
            .fgColor{
                .red { 20 },
                .green{ 20 },
                .blue{ 20 }
            },
            .bgColor{
                .red { 220 },
                .green{ 100 },
                .blue{ 100 }
            }
        };
        static constexpr std::string_view type_{ "Critical" };
        std::string vtBegin_;
    };
}

namespace Clg::Test
{
    template <CriticalEntryMixins... Mixins>
    CriticalEntry<Mixins...>::CriticalEntry() {
        vtBegin_ = VTSequence::formVTBegin(style_);
    }

    template <CriticalEntryMixins... Mixins>
    Status CriticalEntry<Mixins...>::critical(
        this auto& self,
        StringLike auto&& message,
        const std::source_location location)
    {
        if constexpr (std::is_pointer_v<std::remove_cvref_t<decltype(message)>>) {
            if (!message) {
                return Status::InvalidArg;
            }
        }

        auto entry = self.CriticalEntry<Mixins...>::prepare(
            std::forward<decltype(message)>(message),
            location);

        return self.CriticalEntry<Mixins...>::deliver(std::move(entry));
    }

    template <CriticalEntryMixins... Mixins>
    Status CriticalEntry<Mixins...>::critical(
        this auto& self,
        Format format,
        const std::source_location location)
    {
        return self.CriticalEntry<Mixins...>::critical(format.text, location);
    }

    template <CriticalEntryMixins... Mixins>
    auto CriticalEntry<Mixins...>::prepare(
        this auto& self,
        StringLike auto&& message,
        const std::source_location& location)
    {
        auto entry = std::make_unique<CriticalEntry<Mixins...>>(self);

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

    template <CriticalEntryMixins... Mixins>
    Status CriticalEntry<Mixins...>::deliver(
        this auto& self,
        std::unique_ptr<CriticalEntry<Mixins...>>&& entry) 
    {
        if (entry->Entry::outputScheme_.load(std::memory_order_relaxed) == Scheme::Queue) {
            return self.enqueue(std::move(entry));
        }

        entry->expose();
        return Status::Success;
    }

    template <CriticalEntryMixins... Mixins>
    void CriticalEntry<Mixins...>::expose() & {
        throw std::runtime_error{ "CriticalEntry exception test." };
    }

    template <CriticalEntryMixins... Mixins>
    auto CriticalEntry<Mixins...>::format() & {
        std::vector<StringOutputFormat> formatted;

        const auto unpacker = [&]<typename T>() {
            if (this->T::enabled.load(std::memory_order_relaxed)) {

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