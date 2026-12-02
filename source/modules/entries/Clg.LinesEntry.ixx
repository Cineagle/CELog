export module Clg.LinesEntry;
export import Clg.Entry;
export import Clg.OutputManager;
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
    concept LinesEntryMixins =
        std::is_class_v<T> &&
        std::default_initializable<T> &&
        std::is_copy_constructible_v<T>;


    template <LinesEntryMixins... Mixins>
    class LinesEntry :
        public Entry,
        public OutputManager<>,
        public Mixins...
    {
    public:
        LinesEntry();

        LinesEntry(const LinesEntry&) = default;
        virtual ~LinesEntry() override = default;
    private:
        LinesEntry& operator=(const LinesEntry&) = delete;
        LinesEntry(LinesEntry&&) noexcept = delete;
        LinesEntry& operator=(LinesEntry&&) noexcept = delete;
    public:
        Status lines(
            this auto& self,
            const std::size_t count,
            const std::source_location location = std::source_location::current());
    private:
        auto prepare(this auto& self, const std::size_t count, const std::source_location& location);
        Status deliver(this auto& self, std::unique_ptr<LinesEntry<Mixins...>>&& entry);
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
        static constexpr std::string_view type_{ "Lines" };
        std::string vtBegin_;
    };
}

namespace Clg
{
    template <LinesEntryMixins... Mixins>
    LinesEntry<Mixins...>::LinesEntry() {
        vtBegin_ = VTSequence::formVTBegin(style_);
    }

    template <LinesEntryMixins... Mixins>
    Status LinesEntry<Mixins...>::lines(
        this auto& self,
        const std::size_t count,
        const std::source_location location)
    {
        return self.LinesEntry<Mixins...>::deliver(
            self.LinesEntry<Mixins...>::prepare(
                count, location)
        );
    }

    template <LinesEntryMixins... Mixins>
    auto LinesEntry<Mixins...>::prepare(
        this auto& self,
        const std::size_t count,
        const std::source_location& location)
    {
        const std::string message(count, '\n');

        auto entry = std::make_unique<LinesEntry<Mixins...>>(self);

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

    template <LinesEntryMixins... Mixins>
    Status LinesEntry<Mixins...>::deliver(this auto& self, std::unique_ptr<LinesEntry<Mixins...>>&& entry) {
        if (entry->Entry::outputScheme_.load(std::memory_order_relaxed) == Scheme::Queue) {
            return self.enqueue(std::move(entry));
        }

        entry->expose();
        return Status::Success;
    }

    template <LinesEntryMixins... Mixins>
    void LinesEntry<Mixins...>::expose()& {
        this->OutputManager::output(format());
    }

    template <LinesEntryMixins... Mixins>
    auto LinesEntry<Mixins...>::format()& {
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