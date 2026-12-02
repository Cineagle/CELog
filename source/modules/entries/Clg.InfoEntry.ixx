export module Clg.InfoEntry;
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
    concept InfoEntryMixins =
        std::is_class_v<T> &&
        std::default_initializable<T> &&
        std::is_copy_constructible_v<T>;


    template <InfoEntryMixins... Mixins>
    class InfoEntry :
        public Entry,
        public OutputManager<>,
        public Mixins...
    {
    public:
        InfoEntry();

        InfoEntry(const InfoEntry&) = default;
        virtual ~InfoEntry() override = default;
    private:
        InfoEntry& operator=(const InfoEntry&) = delete;
        InfoEntry(InfoEntry&&) noexcept = delete;
        InfoEntry& operator=(InfoEntry&&) noexcept = delete;
    public:
        Status info(
            this auto& self,
            StringLike auto&& message,
            const std::source_location location = std::source_location::current());

        Status info(
            this auto& self,
            Format format,
            const std::source_location location = std::source_location::current());
    private:
        auto prepare(this auto& self, StringLike auto&& message, const std::source_location& location);
        Status deliver(this auto& self, std::unique_ptr<InfoEntry<Mixins...>>&& entry);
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
        static constexpr std::string_view type_{ "Info" };
        std::string vtBegin_;
    };
}

namespace Clg
{
    template <InfoEntryMixins... Mixins>
    InfoEntry<Mixins...>::InfoEntry() {
        vtBegin_ = VTSequence::formVTBegin(style_);
    }

    template <InfoEntryMixins... Mixins>
    Status InfoEntry<Mixins...>::info(
        this auto& self,
        StringLike auto&& message,
        const std::source_location location)
    {
        if constexpr (std::is_pointer_v<std::remove_cvref_t<decltype(message)>>) {
            if (!message) {
                return Status::InvalidArg;
            }
        }

        auto entry = self.InfoEntry<Mixins...>::prepare(
            std::forward<decltype(message)>(message),
            location);

        return self.InfoEntry<Mixins...>::deliver(std::move(entry));
    }

    template <InfoEntryMixins... Mixins>
    Status InfoEntry<Mixins...>::info(
        this auto& self,
        Format format,
        const std::source_location location)
    {
        return self.InfoEntry<Mixins...>::info(format.text, location);
    }

    template <InfoEntryMixins... Mixins>
    auto InfoEntry<Mixins...>::prepare(
        this auto& self,
        StringLike auto&& message,
        const std::source_location& location)
    {
        auto entry = std::make_unique<InfoEntry<Mixins...>>(self);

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

    template <InfoEntryMixins... Mixins>
    Status InfoEntry<Mixins...>::deliver(
        this auto& self,
        std::unique_ptr<InfoEntry<Mixins...>>&& entry) 
    {
        if (entry->Entry::outputScheme_.load(std::memory_order_relaxed) == Scheme::Queue) {
            return self.enqueue(std::move(entry));
        }

        entry->expose();
        return Status::Success;
    }

    template <InfoEntryMixins... Mixins>
    void InfoEntry<Mixins...>::expose()& {
        this->OutputManager::output(format());
    }

    template <InfoEntryMixins... Mixins>
    auto InfoEntry<Mixins...>::format()& {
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