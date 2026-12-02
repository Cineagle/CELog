export module Clg.Concepts;
export import std;


export namespace Clg
{
    enum class Status { Success, InvalidArg, InvalidCalculation, Error };


    template <typename T, typename CharT>
    concept StringLikeT =
        std::convertible_to<T, std::basic_string_view<CharT>> ||
        std::convertible_to<T, std::basic_string<CharT>>;

    template <typename T>
    concept StringLike =
        std::convertible_to<T, std::string_view> ||
        std::convertible_to<T, std::string>;

    template <typename T>
    concept WStringLike =
        std::convertible_to<T, std::wstring_view> ||
        std::convertible_to<T, std::wstring>;

    template <typename T, typename U>
    concept ForwardedAs =
        std::same_as<std::remove_cvref_t<T>, U>;
}