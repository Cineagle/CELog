module;
#include <windows.h>
#include <Lmcons.h>

export module Clg.Test.UserNameField;
export import Clg.VTSequence;
export import Clg.StringOutputFormat;
export import Clg.Padding;
export import Clg.Exception;
export import std;


export namespace Clg::Test
{
    class UserNameField :
        public PaddingProperty,
        public VTSequence
    {
    public:
        UserNameField(const UserNameField& other);

        UserNameField() = default;
        virtual ~UserNameField() = default;
    private:
        UserNameField& operator=(const UserNameField&) = delete;
        UserNameField(UserNameField&&) noexcept = delete;
        UserNameField& operator=(UserNameField&&) noexcept = delete;
    public:
        void enable() & noexcept;
        void disable() & noexcept;
    protected:
        void prepare(auto&&... args) &;

        StringOutputFormat format(const std::string_view entryVTBegin) const &;
    protected:
        std::atomic<bool> enabled_{};
    private:
        std::optional<std::string> userName_;
    };
}

namespace Clg::Test
{
    UserNameField::UserNameField(const UserNameField& other) :
        PaddingProperty{ other },
        VTSequence{ other }
    {
        enabled_.store(other.enabled_.load(std::memory_order_relaxed), std::memory_order_relaxed);
    }

    void UserNameField::enable() & noexcept {
        enabled_.store(true, std::memory_order_relaxed);
    }

    void UserNameField::disable() & noexcept {
        enabled_.store(false, std::memory_order_relaxed);
    }

    void UserNameField::prepare(auto&&... args) & {
        char username[UNLEN + 1]{};
        unsigned long size{ UNLEN + 1 };
        if (GetUserNameA(username, &size)) {
            userName_.emplace(username);
        }
        else {
            userName_.emplace("unknown");
        }
    }

    StringOutputFormat UserNameField::format(const std::string_view entryVTBegin) const & {
        std::string text;

        const auto paddingSnapshot = paddingStrings_.load(std::memory_order_relaxed);
        if (paddingSnapshot) {
            text.append(paddingSnapshot->breakBefore);
            text.append(paddingSnapshot->spaceBefore);
        }

        text.push_back('[');
        text.append(userName_.value());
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