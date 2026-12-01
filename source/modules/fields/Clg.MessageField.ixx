export module Clg.MessageField;
export import Clg.VTSequence;
export import Clg.StringOutputFormat;
export import Clg.Padding;
export import Clg.MessagePrepare;
export import Clg.Exception;
export import std;


export namespace Clg
{
    template <typename... Ts>
    concept MessageFieldPrepareSupport =
        (std::same_as<std::remove_cvref_t<Ts>, MessagePrepare> || ...);


    class MessageField :
        public PaddingProperty,
        public VTSequence
    {
    public:
        MessageField(const MessageField& other);

        MessageField() = default;
        virtual ~MessageField() = default;
    private:
        MessageField& operator=(const MessageField&) = delete;
        MessageField(MessageField&&) noexcept = delete;
        MessageField& operator=(MessageField&&) noexcept = delete;
    public:
        void enable() & noexcept;
        void disable() & noexcept;
    protected:
        template <typename... Ts>
            requires MessageFieldPrepareSupport<Ts...>
        void prepare(Ts&&... args)&;

        StringOutputFormat format(const std::string_view entryVTBegin) const&;
    protected:
        std::atomic<bool> enabled_{};
    private:
        std::optional<std::string> message_;
    };
}

namespace Clg
{
    MessageField::MessageField(const MessageField& other) :
        PaddingProperty{ other },
        VTSequence{ other }
    {
        enabled_.store(other.enabled_.load(std::memory_order_relaxed), std::memory_order_relaxed);
    }

    void MessageField::enable() & noexcept {
        enabled_.store(true, std::memory_order_relaxed);
    }

    void MessageField::disable() & noexcept {
        enabled_.store(false, std::memory_order_relaxed);
    }

    template <typename... Ts>
        requires MessageFieldPrepareSupport<Ts...>
    void MessageField::prepare(Ts&&... args)& {
        const auto unpacker = [&]<typename T>(T && arg) {
            if constexpr (std::same_as<std::remove_cvref_t<T>, MessagePrepare>) {
                message_.emplace(arg.message);
            }
        };

        ((unpacker.operator() < Ts > (std::forward<Ts>(args))), ...);
    }

    StringOutputFormat MessageField::format(const std::string_view entryVTBegin) const& {
        std::string text;

        const auto paddingSnapshot = paddingStrings_.load(std::memory_order_relaxed);
        if (paddingSnapshot) {
            text.append(paddingSnapshot->breakBefore);
            text.append(paddingSnapshot->spaceBefore);
        }

        text.append(message_.value());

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