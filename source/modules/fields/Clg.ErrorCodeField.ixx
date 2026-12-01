module;
#include <windows.h>

export module Clg.ErrorCodeField;
export import Clg.VTSequence;
export import Clg.StringOutputFormat;
export import Clg.Padding;
export import Clg.Exception;
export import std;


export namespace Clg
{
    class ErrorCodeField :
        public PaddingProperty,
        public VTSequence
    {
    public:
        ErrorCodeField(const ErrorCodeField& other);

        ErrorCodeField() = default;
        virtual ~ErrorCodeField() = default;
    private:
        ErrorCodeField& operator=(const ErrorCodeField&) = delete;
        ErrorCodeField(ErrorCodeField&&) noexcept = delete;
        ErrorCodeField& operator=(ErrorCodeField&&) noexcept = delete;
    public:
        void enable() & noexcept;
        void disable() & noexcept;
    protected:
        void prepare(auto&&... args)&;
        StringOutputFormat format(const std::string_view entryVTBegin) const&;
    protected:
        std::atomic<bool> enabled_{};
    private:
        std::optional<std::error_code> errorCode_;
    };
}

namespace Clg
{
    ErrorCodeField::ErrorCodeField(const ErrorCodeField& other) :
        PaddingProperty{ other },
        VTSequence{ other }
    {
        enabled_.store(other.enabled_.load(std::memory_order_relaxed), std::memory_order_relaxed);
    }

    void ErrorCodeField::enable() & noexcept {
        enabled_.store(true, std::memory_order_relaxed);
    }

    void ErrorCodeField::disable() & noexcept {
        enabled_.store(false, std::memory_order_relaxed);
    }

    void ErrorCodeField::prepare(auto&&... args)& {
        errorCode_.emplace(static_cast<int>(GetLastError()), std::system_category());
    }

    StringOutputFormat ErrorCodeField::format(const std::string_view entryVTBegin) const& {
        std::string text;

        const auto paddingSnapshot = paddingStrings_.load(std::memory_order_relaxed);
        if (paddingSnapshot) {
            text.append(paddingSnapshot->breakBefore);
            text.append(paddingSnapshot->spaceBefore);
        }

        text.append("*Last Error Code:*");

        text.append("\n- Value: ");
        text.append(std::to_string(errorCode_.value().value()));

        text.append("\n- Description: `");
        text.append(errorCode_.value().message());
        text.push_back('`');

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