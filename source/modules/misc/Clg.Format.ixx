export module Clg.Format;
export import Clg.Exception;
export import std;


export namespace Clg
{
    class Format {
    public:
        Format(const std::string_view format, auto&&... args);
    private:
        Format() = delete;
        Format(const Format&) = delete;
        Format& operator=(const Format&) = delete;
        Format(Format&&) noexcept = delete;
        Format& operator=(Format&&) noexcept = delete;
    public:
        std::string text;
    };
}

namespace Clg
{
    Format::Format(const std::string_view format, auto&&... args) {
        try {
            text = std::vformat(format, std::make_format_args(args...));
        }
        catch (const std::format_error& ex) {
            Exception{ 
                std::format("Formatting error: {} `format` is \"{}\".", ex.what(), format),
                Exception::Throwing::Disallow,
                Exception::FullDescription::Allow
            };
        }
    }
}