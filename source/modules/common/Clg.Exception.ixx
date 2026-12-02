module;
#include <windows.h>

export module Clg.Exception;
export import std;


export namespace Clg
{
    class Exception final {
    public:
        enum class Throwing { Allow, Disallow };
        enum class FullDescription { Allow, Disallow };
    public:
        explicit Exception(const std::string_view message,
            const Throwing throwing = Throwing::Allow,
            const FullDescription fullDescription = FullDescription::Allow,
            const std::source_location location = std::source_location::current());
    private:
        Exception() = delete;
        Exception(const Exception&) = delete;
        Exception& operator=(const Exception&) = delete;
        Exception(Exception&&) noexcept = delete;
        Exception& operator=(Exception&&) noexcept = delete;
    public:
        std::string_view message() const&;
        std::string_view fullDescription() const& noexcept;
        static bool isExceptionStored() noexcept;
        static void resetExceptionStoredFlag() noexcept;
    private:
        void storeException()&;
        std::string formError() const&;
        std::string formLocation(const std::source_location location) const&;
        std::string formTrace() const&;
    private:
        std::string message_;
        std::string fullDescription_;

        inline static std::mutex mutex_;
        inline static std::atomic<bool> exceptionStored_{};
    };
}

export namespace Clg
{
    Exception::Exception(
        const std::string_view message,
        const Throwing throwing,
        const FullDescription fullDescription,
        const std::source_location location) :

        message_{ message }
    {
        if (fullDescription == FullDescription::Allow) {
            std::string text{ "# Exception" };

            text.append("\n\n*Message:*\n");
            text.append(message);

            text.append(formError());
            text.append(formLocation(location));
            text.append(formTrace());

            fullDescription_ = std::move(text);
        }
        else {
            fullDescription_ = message;
        }

        storeException();

        if (throwing == Throwing::Allow) {
            throw std::exception{ "Read file `Clg exception.md` for the info." };
        }
    }

    void Exception::storeException()& {
        const std::lock_guard lock{ mutex_ };

        if (exceptionStored_.load(std::memory_order_relaxed)) {
            return;
        }

        std::ofstream file{ "Clg exception.md" };
        file << fullDescription_;
        exceptionStored_.store(true, std::memory_order_release);
    }

    bool Exception::isExceptionStored() noexcept {
        return exceptionStored_.load(std::memory_order_relaxed);
    }

    void Exception::resetExceptionStoredFlag() noexcept {
        exceptionStored_.store(false, std::memory_order_release);
    }

    std::string_view Exception::message() const& {
        return message_;
    }

    std::string_view Exception::fullDescription() const& noexcept {
        return fullDescription_;
    }

    std::string Exception::formError() const& {
        const std::error_code code{ static_cast<int>(GetLastError()), std::system_category() };

        std::string text;

        text.append("\n\n*Last Error Code:*");

        text.append("\n- Value: ");
        text.append(std::to_string(code.value()));

        text.append("\n- Description: `");
        text.append(code.message());
        text.push_back('`');

        return text;
    }

    std::string Exception::formLocation(const std::source_location location) const& {
#ifndef NDEBUG 
        const std::string file{ std::filesystem::path(location.file_name()).filename().string() };
#else
        const std::string file{ location.file_name() };
#endif
        std::string text;

        text.append("\n\n*Location:*");

        text.append("\n- File: `");
        text.append(file);
        text.push_back('`');

        text.append("\n- Line: ");
        text.append(std::to_string(location.line()));

        text.append("\n- Column: ");
        text.append(std::to_string(location.column()));

        text.append("\n- Function: `");
        text.append(location.function_name());
        text.push_back('`');

        return text;
    }

    std::string Exception::formTrace() const& {
        std::string text;
        text.append("\n\n*StackTrace:*");

#ifndef NDEBUG
        for (const auto& entry : std::stacktrace::current()) {
            text.append("\n-----------------------------------------------");

            text.append("\n- File: `");
            text.append(entry.source_file());

            text.append("`\n- Line: ");
            text.append(std::to_string(entry.source_line()));

            text.append("\n- Function: `");
            text.append(entry.description());
            text.push_back('`');
        }
        text.append("\n-----------------------------------------------");
#else
        text.append("\n-----------------------------------------------");
        text.append("\n`StackTrace not captured in Release build.`");
        text.append("\n-----------------------------------------------");
#endif
        return text;
    }
}