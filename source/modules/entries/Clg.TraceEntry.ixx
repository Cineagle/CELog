export module Clg.TraceEntry;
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
    concept TraceEntryMixins =
        std::is_class_v<T> &&
        std::default_initializable<T> &&
        std::is_copy_constructible_v<T>;


    template <TraceEntryMixins... Mixins>
    class TraceEntry :
        public Entry,
        public OutputManager<>,
        public Mixins...
    {
    public:
        TraceEntry();

        TraceEntry(const TraceEntry&) = default;
        virtual ~TraceEntry() override = default;
    private:
        TraceEntry& operator=(const TraceEntry&) = delete;
        TraceEntry(TraceEntry&&) noexcept = delete;
        TraceEntry& operator=(TraceEntry&&) noexcept = delete;
    public:
        Status trace(
            this auto& self,
            StringLike auto&& message,
            const std::source_location location = std::source_location::current());

        Status trace(
            this auto& self,
            Format format,
            const std::source_location location = std::source_location::current());

        Status trace(
            this auto& self,
            const std::source_location location = std::source_location::current());
    private:
        auto prepare(this auto& self, StringLike auto&& message, const std::source_location& location);
        Status deliver(this auto& self, std::unique_ptr<TraceEntry<Mixins...>>&& entry);
        static std::string formTrace();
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
        static constexpr std::string_view type_{ "Trace" };
        std::string vtBegin_;
    };
}

namespace Clg
{
    template <TraceEntryMixins... Mixins>
    TraceEntry<Mixins...>::TraceEntry() {
        vtBegin_ = VTSequence::formVTBegin(style_);
    }

    template <TraceEntryMixins... Mixins>
    Status TraceEntry<Mixins...>::trace(
        this auto& self,
        StringLike auto&& message,
        const std::source_location location)
    {
        if constexpr (std::is_pointer_v<std::remove_cvref_t<decltype(message)>>) {
            if (!message) {
                return Status::InvalidArg;
            }
        }

        auto entry = self.TraceEntry<Mixins...>::prepare(
            std::forward<decltype(message)>(message),
            location);

        return self.TraceEntry<Mixins...>::deliver(std::move(entry));
    }

    template <TraceEntryMixins... Mixins>
    Status TraceEntry<Mixins...>::trace(
        this auto& self,
        Format format,
        const std::source_location location)
    {
        return self.TraceEntry<Mixins...>::trace(format.text, location);
    }

    template <TraceEntryMixins... Mixins>
    Status TraceEntry<Mixins...>::trace(this auto& self, const std::source_location location) {
        return self.TraceEntry<Mixins...>::trace("", location);
    }

    template <TraceEntryMixins... Mixins>
    auto TraceEntry<Mixins...>::prepare(
        this auto& self,
        StringLike auto&& message,
        const std::source_location& location)
    {
        std::string formed{ std::forward<decltype(message)>(message) };
        formed.append(self.TraceEntry<Mixins...>::formTrace());

        auto entry = std::make_unique<TraceEntry<Mixins...>>(self);

        const auto unpacker = [&]<typename T>() {
            if (entry->T::enabled_.load(std::memory_order_relaxed)) {
                entry->T::prepare(
                    TypePrepare{ type_ },
                    LoggerNamePrepare{ self.loggerName },
                    MessagePrepare{ formed },
                    LocationPrepare{ location }
                );
            }
        };

        ((unpacker.operator()<Mixins>()), ...);

        return entry;
    }

    template <TraceEntryMixins... Mixins>
    Status TraceEntry<Mixins...>::deliver(this auto& self,
        std::unique_ptr<TraceEntry<Mixins...>>&& entry)
    {
        if (entry->Entry::outputScheme_.load(std::memory_order_relaxed) == Scheme::Queue) {
            return self.enqueue(std::move(entry));
        }

        entry->expose();
        return Status::Success;
    }

    template <TraceEntryMixins... Mixins>
    std::string TraceEntry<Mixins...>::formTrace() {
        std::string text;
#ifdef NDEBUG
        text.append("-----------------------------------------------");
        text.append("\n`StackTrace not captured in Release build.`");
        text.append("\n-----------------------------------------------");
#else
        for (const auto& entry : std::stacktrace::current() | std::views::drop(5)) {
            text.append("-----------------------------------------------");

            text.append("\n- File: `");
            text.append(entry.source_file());

            text.append("`\n- Line: ");
            text.append(std::to_string(entry.source_line()));

            text.append("\n- Function: `");
            text.append(entry.description());
            text.append("`\n");
        }
        text.append("-----------------------------------------------");
#endif
        return text;
    }

    template <TraceEntryMixins... Mixins>
    void TraceEntry<Mixins...>::expose()& {
        this->OutputManager::output(format());
    }

    template <TraceEntryMixins... Mixins>
    auto TraceEntry<Mixins...>::format()& {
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