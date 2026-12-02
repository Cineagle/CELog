module;
#include <windows.h>

export module Clg.Test.WindowsEventOutput;
export import Clg.Output;
export import Clg.StringOutputFormat;
export import Clg.Exception;
export import std;


export namespace Clg::Test
{
    class WindowsEventOutput final :
        public Output<std::vector<StringOutputFormat>>
    {
    public:
        WindowsEventOutput();
        virtual ~WindowsEventOutput() override;
    private:
        WindowsEventOutput(const WindowsEventOutput&) = delete;
        WindowsEventOutput& operator=(const WindowsEventOutput&) = delete;
        WindowsEventOutput(WindowsEventOutput&&) noexcept = delete;
        WindowsEventOutput& operator=(WindowsEventOutput&&) noexcept = delete;
    public:
        static std::shared_ptr<WindowsEventOutput> create();
        virtual void output(const std::vector<StringOutputFormat>& formatted) & override;
    private:
        HANDLE event_{};
        std::mutex outputMutex_;
    };
}

namespace Clg::Test
{
    WindowsEventOutput::WindowsEventOutput() {
        event_ = RegisterEventSourceA(NULL, "CE::Test::Logger");
        if (!event_) {
            Exception{
                "`RegisterEventSourceA` failed.",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }
    }

    WindowsEventOutput::~WindowsEventOutput() {
        if (event_) {
            DeregisterEventSource(event_);
        }
    }

    std::shared_ptr<WindowsEventOutput> WindowsEventOutput::create() {
        return std::make_shared<WindowsEventOutput>();
    }

    void WindowsEventOutput::output(const std::vector<StringOutputFormat>& formatted) & {
        const std::lock_guard lock{ outputMutex_ };

        for (const auto& item : formatted) {
            if (item.output && !item.output.value().empty()) {
                LPCSTR msgs[1]{ item.output.value().c_str() };
                
                if (item.type) {
                    if (item.type.value().compare("Info") == 0) {
                        ReportEventA(event_, EVENTLOG_INFORMATION_TYPE, 0, 0, NULL, 1, 0,
                            msgs, NULL);
                    }
                    else if (item.type.value().compare("Error") == 0) {
                        ReportEventA(event_, EVENTLOG_ERROR_TYPE, 0, 0, NULL, 1, 0,
                            msgs, NULL);
                    }
                    else {
                        ReportEventA(event_, EVENTLOG_INFORMATION_TYPE, 0, 0, NULL, 1, 0,
                            msgs, NULL);
                    }
                }
            }
        }
    }
}