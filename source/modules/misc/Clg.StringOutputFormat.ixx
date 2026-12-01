export module Clg.StringOutputFormat;
export import Clg.VTStyle;
export import std;


export namespace Clg
{
    class StringOutputFormat {
    public:
        std::optional<std::string_view> type;
        std::optional<std::string> output;
        std::optional<std::string> vtBegin;
        std::optional<VTStyle> style;
    };
}