export module Clg.TypeField;
export import Clg.VTSequence;
export import Clg.StringOutputFormat;
export import Clg.Padding;
export import Clg.TypePrepare;
export import Clg.Exception;
export import std;


export namespace Clg
{
    template <typename... Ts>
    concept TypeFieldPrepareSupport =
        (std::same_as<std::remove_cvref_t<Ts>, TypePrepare> || ...);


    class TypeField :
        public PaddingProperty,
        public VTSequence
    {
    public:
        TypeField(const TypeField& other);

        TypeField() = default;
        virtual ~TypeField() = default;
    private:
        TypeField& operator=(const TypeField&) = delete;
        TypeField(TypeField&&) noexcept = delete;
        TypeField& operator=(TypeField&&) noexcept = delete;
    public:
        void enable() & noexcept;
        void disable() & noexcept;
    protected:
        template <typename... Ts>
            requires TypeFieldPrepareSupport<Ts...>
        void prepare(Ts&&... args)&;

        StringOutputFormat format(const std::string_view entryVTBegin) const&;
    protected:
        std::atomic<bool> enabled_{};
    private:
        std::optional<std::string_view> type_;
    };
}

namespace Clg
{
    TypeField::TypeField(const TypeField& other) :
        PaddingProperty{ other },
        VTSequence{ other }
    {
        enabled_.store(other.enabled_.load(std::memory_order_relaxed), std::memory_order_relaxed);
    }

    void TypeField::enable() & noexcept {
        enabled_.store(true, std::memory_order_relaxed);
    }

    void TypeField::disable() & noexcept {
        enabled_.store(false, std::memory_order_relaxed);
    }

    template <typename... Ts>
        requires TypeFieldPrepareSupport<Ts...>
    void TypeField::prepare(Ts&&... args)& {
        const auto unpacker = [&]<typename T>(T && arg) {
            if constexpr (std::same_as<std::remove_cvref_t<T>, TypePrepare>) {
                type_.emplace(arg.type);
            }
        };

        ((unpacker.operator() < Ts > (std::forward<Ts>(args))), ...);
    }

    StringOutputFormat TypeField::format(const std::string_view entryVTBegin) const& {
        std::string text;

        const auto paddingSnapshot = paddingStrings_.load(std::memory_order_relaxed);
        if (paddingSnapshot) {
            text.append(paddingSnapshot->breakBefore);
            text.append(paddingSnapshot->spaceBefore);
        }

        text.push_back('[');
        text.append(type_.value());
        text.push_back(']');

        if (paddingSnapshot) {
            text.append(paddingSnapshot->spaceAfter);
            text.append(paddingSnapshot->breakAfter);
        }

        StringOutputFormat formatted;

        if (VTSequence::enabled_.load(std::memory_order_relaxed)) {
            const auto userVTBegin = vtBegin_.load(std::memory_order_relaxed);
            if (userVTBegin) {
                formatted.vtBegin.emplace(std::move(*userVTBegin));
            }
            else {
                formatted.vtBegin.emplace(entryVTBegin);
            }
        }

        formatted.output = std::move(text);

        return formatted;
    }
}