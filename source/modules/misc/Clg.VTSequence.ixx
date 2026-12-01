export module Clg.VTSequence;
export import Clg.VTStyle;
export import std;


export namespace Clg
{
    class VTSequence {
    public:
        VTSequence(const VTSequence& other);
        VTSequence(VTSequence&& other) noexcept;

        VTSequence() = default;
        virtual ~VTSequence() = default;
    private:
        VTSequence& operator=(const VTSequence&) = delete;
        VTSequence& operator=(VTSequence&&) noexcept = delete;
    public:
        static std::string formVTBegin(const VTStyle style);
        void enable() & noexcept;
        void disable() & noexcept;
        void style(const VTStyle style)&;
        void clear()&;
    protected:
        std::atomic<bool> enabled_{};
        std::atomic<std::shared_ptr<std::string>> vtBegin_;
    };
}

namespace Clg
{
    VTSequence::VTSequence(const VTSequence& other) {
        enabled_.store(other.enabled_.load(std::memory_order_relaxed), std::memory_order_relaxed);

        const auto snapshot = other.vtBegin_.load(std::memory_order_relaxed);
        if (snapshot) {
            vtBegin_.store(std::make_shared<std::string>(*snapshot),
                std::memory_order_relaxed);
        }
    }

    VTSequence::VTSequence(VTSequence&& other) noexcept {
        enabled_.store(other.enabled_.load(std::memory_order_relaxed), std::memory_order_relaxed);

        const auto snapshot = other.vtBegin_.load(std::memory_order_relaxed);
        if (snapshot) {
            vtBegin_.store(std::make_shared<std::string>(std::move(*snapshot)),
                std::memory_order_relaxed);
        }
    }

    void VTSequence::enable() & noexcept {
        enabled_.store(true, std::memory_order_relaxed);
    }

    void VTSequence::disable() & noexcept {
        enabled_.store(false, std::memory_order_relaxed);
    }

    void VTSequence::style(const VTStyle style)& {
        vtBegin_.store(std::make_shared<std::string>(formVTBegin(style)),
            std::memory_order_relaxed);
    }

    void VTSequence::clear()& {
        vtBegin_.store(nullptr, std::memory_order_relaxed);
    }

    std::string VTSequence::formVTBegin(const VTStyle style) {
        std::string text{ "\x1b[" };

        auto first = true;

        if (style.effect != VTStyle::Effect::None) {
            text.append(std::to_string(static_cast<int>(style.effect)));
            first = false;
        }

        if (!first) {
            text.push_back(';');
        }
        text.append("38;2;");
        text.append(std::to_string(style.fgColor.red));
        text.push_back(';');
        text.append(std::to_string(style.fgColor.green));
        text.push_back(';');
        text.append(std::to_string(style.fgColor.blue));
        first = false;

        if (!first) {
            text.push_back(';');
        }
        text.append("48;2;");
        text.append(std::to_string(style.bgColor.red));
        text.push_back(';');
        text.append(std::to_string(style.bgColor.green));
        text.push_back(';');
        text.append(std::to_string(style.bgColor.blue));

        text.push_back('m');

        return text;
    }
}