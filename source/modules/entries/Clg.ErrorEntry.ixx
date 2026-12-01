export module Clg.ErrorEntry;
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
    concept ErrorEntryMixins =
        std::is_class_v<T> &&
        std::default_initializable<T> &&
        std::is_copy_constructible_v<T>;


    template <ErrorEntryMixins... Mixins>
    class ErrorEntry :
        public Entry,
        public OutputManager<>,
        public Mixins...
    {
    public:
        ErrorEntry();

        ErrorEntry(const ErrorEntry&) = default;
        virtual ~ErrorEntry() override = default;
    private:
        ErrorEntry& operator=(const ErrorEntry&) = delete;
        ErrorEntry(ErrorEntry&&) noexcept = delete;
        ErrorEntry& operator=(ErrorEntry&&) noexcept = delete;
    public:
        bool error(
            this auto& self,
            StringLike auto&& message,
            const std::source_location location = std::source_location::current());

        bool error(
            this auto& self,
            Format format,
            const std::source_location location = std::source_location::current());
    private:
        auto prepare(
            this auto& self,
            StringLike auto&& message,
            const std::source_location& location);

        bool deliver(this auto& self, std::unique_ptr<ErrorEntry<Mixins...>>&& entry);
        virtual void expose() & override;
        auto format() &;
    private:
        static constexpr VTStyle style{ 
            .fgColor{
                .red { 255 },
                .green{ 150 },
                .blue{ 150 }
            },
            .bgColor{
                .red { 12 },
                .green{ 12 },
                .blue{ 12 }
            }
        };
        static constexpr std::string_view type{ "Error" };
        std::string vtBegin;
    };
}

namespace Clg
{
    template <ErrorEntryMixins... Mixins>
    ErrorEntry<Mixins...>::ErrorEntry() {
        vtBegin = VTSequence::formVTBegin(style);
    }

    template <ErrorEntryMixins... Mixins>
    bool ErrorEntry<Mixins...>::error(
        this auto& self,
        StringLike auto&& message,
        const std::source_location location)
    {
        return self.ErrorEntry<Mixins...>::deliver(
            self.ErrorEntry<Mixins...>::prepare(
                std::forward<decltype(message)>(message), location)
        );
    }

    template <ErrorEntryMixins... Mixins>
    bool ErrorEntry<Mixins...>::error(
        this auto& self,
        Format format,
        const std::source_location location)
    {
        return self.ErrorEntry<Mixins...>::error(format.text, location);
    }

    template <ErrorEntryMixins... Mixins>
    auto ErrorEntry<Mixins...>::prepare(
        this auto& self,
        StringLike auto&& message,
        const std::source_location& location) 
    {
        if constexpr (std::is_pointer_v<std::remove_cvref_t<decltype(message)>>) {
            if (!message) {
                throw Exception{ "`message` is nullptr." };
            }
        }

        auto entry = std::make_unique<ErrorEntry<Mixins...>>(self);

        const auto unpacker = [&]<typename T>() {
            if (entry->T::enabled.load(std::memory_order_relaxed)) {
                entry->T::prepare(
                    TypePrepare{ type },
                    LoggerNamePrepare{ self.loggerName },
                    MessagePrepare{ message },
                    LocationPrepare{ location }
                );
            }
        };

        ((unpacker.operator()<Mixins>()), ...);

        return entry;
    }

    template <ErrorEntryMixins... Mixins>
    bool ErrorEntry<Mixins...>::deliver(this auto& self, std::unique_ptr<ErrorEntry<Mixins...>>&& entry) {
        if (entry->Entry::outputScheme.load(std::memory_order_relaxed) == Scheme::Queue) {
            return self.enqueue(std::move(entry));
        }
        entry->expose();
        return true;
    }

    template <ErrorEntryMixins... Mixins>
    void ErrorEntry<Mixins...>::expose() & {
        this->OutputManager::output(format());
    }

    template <ErrorEntryMixins... Mixins>
    auto ErrorEntry<Mixins...>::format() & {
        std::vector<StringOutputFormat> formatted;

        const auto unpacker = [&]<typename T>() {
            if (this->T::enabled.load(std::memory_order_relaxed)) {
               
                static_assert(
                    std::same_as<
                    std::remove_cvref_t<decltype(this->T::format(std::declval<std::string_view>()))>,
                    StringOutputFormat>,
                    "`format` return type mismatch."
                );

                auto item = this->T::format(vtBegin);
                item.type.emplace(type);
                item.style.emplace(style);

                formatted.push_back(std::move(item));
            }
        };

        ((unpacker.operator()<Mixins>()), ...);
         
        return formatted;
    }
}