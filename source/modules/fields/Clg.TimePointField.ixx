export module Clg.TimePointField;
export import Clg.VTSequence;
export import Clg.StringOutputFormat;
export import Clg.Padding;
export import Clg.Exception;
export import std;


export namespace Clg
{
    class TimePointField :
        public PaddingProperty,
        public VTSequence
    {
    public:
        enum class Precision { None, Milli, Micro, Nano };
    public:
        TimePointField(const TimePointField& other);

        TimePointField() = default;
        virtual ~TimePointField() = default;
    private:
        TimePointField& operator=(const TimePointField&) = delete;
        TimePointField(TimePointField&&) noexcept = delete;
        TimePointField& operator=(TimePointField&&) noexcept = delete;
    public:
        void enable() & noexcept;
        void disable() & noexcept;
        void precision(const Precision precision);
    protected:
        void prepare(auto&&... args)&;
        StringOutputFormat format(const std::string_view entryVTBegin) const&;
    protected:
        std::atomic<bool> enabled_{};
    private:
        std::atomic<Precision> timePrecision_{ Precision::None };
        std::optional<std::chrono::system_clock::time_point> timePoint_;
    };
}

namespace Clg
{
    TimePointField::TimePointField(const TimePointField& other) :
        PaddingProperty{ other },
        VTSequence{ other }
    {
        enabled_.store(other.enabled_.load(std::memory_order_relaxed), std::memory_order_relaxed);

        timePrecision_.store(other.timePrecision_.load(std::memory_order_relaxed),
            std::memory_order_relaxed);
    }

    void TimePointField::enable() & noexcept {
        enabled_.store(true, std::memory_order_relaxed);
    }

    void TimePointField::disable() & noexcept {
        enabled_.store(false, std::memory_order_relaxed);
    }

    void TimePointField::precision(const Precision precision) {
        timePrecision_.store(precision, std::memory_order_relaxed);
    }

    void TimePointField::prepare(auto&&... args)& {
        timePoint_.emplace(std::chrono::system_clock::now());
    }

    StringOutputFormat TimePointField::format(const std::string_view entryVTBegin) const& {
        std::string text;

        const auto paddingSnapshot = paddingStrings_.load(std::memory_order_relaxed);
        if (paddingSnapshot) {
            text.append(paddingSnapshot->breakBefore);
            text.append(paddingSnapshot->spaceBefore);
        }

        const std::chrono::zoned_time<std::chrono::seconds> zonedTime{
                std::chrono::current_zone(),
                std::chrono::floor<std::chrono::seconds>(timePoint_.value())
        };

        std::format_to(std::back_inserter(text), "{:%d.%m.%Y %H:%M:%S}", zonedTime);

        switch (timePrecision_.load(std::memory_order_acquire)) {
        case Precision::Milli:
        {
            auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                timePoint_.value().time_since_epoch()) % 1000;
            std::format_to(std::back_inserter(text), ".{:03}", ms.count());
        }
        break;
        case Precision::Micro:
        {
            auto us = std::chrono::duration_cast<std::chrono::microseconds>(
                timePoint_.value().time_since_epoch()) % 1'000'000;
            std::format_to(std::back_inserter(text), ".{:06}", us.count());
        }
        break;
        case Precision::Nano:
        {
            auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
                timePoint_.value().time_since_epoch()) % 1'000'000'000;
            std::format_to(std::back_inserter(text), ".{:09}", ns.count());
        }
        break;
        }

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