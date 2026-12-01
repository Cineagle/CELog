export module Clg.LocationField;
export import Clg.VTSequence;
export import Clg.StringOutputFormat;
export import Clg.Padding;
export import Clg.LocationPrepare;
export import Clg.Exception;
export import std;


export namespace Clg
{
    template <typename... Ts>
    concept LocationFieldPrepareSupport =
        (std::same_as<std::remove_cvref_t<Ts>, LocationPrepare> || ...);


    class LocationField :
        public PaddingProperty,
        public VTSequence
    {
    public:
        LocationField(const LocationField& other);

        LocationField() = default;
        virtual ~LocationField() = default;
    private:
        LocationField& operator=(const LocationField&) = delete;
        LocationField(LocationField&&) noexcept = delete;
        LocationField& operator=(LocationField&&) noexcept = delete;
    public:
        void enable() & noexcept;
        void disable() & noexcept;
    protected:
        template <typename... Ts>
            requires LocationFieldPrepareSupport<Ts...>
        void prepare(Ts&&... args)&;

        StringOutputFormat format(const std::string_view entryVTBegin) const&;
    protected:
        std::atomic<bool> enabled_{};
    private:
        std::optional<std::source_location> location_;
    };
}

namespace Clg
{
    LocationField::LocationField(const LocationField& other) :
        PaddingProperty{ other },
        VTSequence{ other }
    {
        enabled_.store(other.enabled_.load(std::memory_order_relaxed), std::memory_order_relaxed);
    }

    void LocationField::enable() & noexcept {
        enabled_.store(true, std::memory_order_relaxed);
    }

    void LocationField::disable() & noexcept {
        enabled_.store(false, std::memory_order_relaxed);
    }

    template <typename... Ts>
        requires LocationFieldPrepareSupport<Ts...>
    void LocationField::prepare(Ts&&... args)& {
        const auto unpacker = [&]<typename T>(T && arg) {
            if constexpr (std::same_as<std::remove_cvref_t<T>, LocationPrepare>) {
                location_.emplace(arg.location);
            }
        };

        ((unpacker.operator() < Ts > (std::forward<Ts>(args))), ...);
    }

    StringOutputFormat LocationField::format(const std::string_view entryVTBegin) const& {
        std::string text;

        const auto paddingSnapshot = paddingStrings_.load(std::memory_order_relaxed);
        if (paddingSnapshot) {
            text.append(paddingSnapshot->breakBefore);
            text.append(paddingSnapshot->spaceBefore);
        }

        text.append("*Location:*");
        text.append("\n- File: `");

#ifdef NDEBUG 
        const std::string file{ std::filesystem::path(location.value().file_name()).
            filename().string() };
#else
        const std::string file{ location_.value().file_name() };
#endif

        text.append(file);
        text.push_back('`');

        text.append("\n- Line: ");
        text.append(std::to_string(location_.value().line()));

        text.append("\n- Column: ");
        text.append(std::to_string(location_.value().column()));

        text.append("\n- Function: `");
        text.append(location_.value().function_name());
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