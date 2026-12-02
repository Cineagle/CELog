module;
#include <windows.h>
#include <stdio.h>

export module Clg.ConsoleStringOutput;
export import Clg.Output;
export import Clg.BasicCharBufferWriter;
export import Clg.StringOutputFormat;
export import Clg.VTSequence;
export import Clg.Concepts;
export import Clg.Exception;
export import std;


export namespace Clg
{
    class ConsoleDesc final {
    public:
        std::wstring consoleTitle{ L"Console" };
        std::wstring fontFaceName{ L"Consolas" };
        unsigned int fontSizeX{ 20 };
        unsigned int fontSizeY{ 20 };
        unsigned int fontWeight{ 500 };
        bool vtEnabled{};
    };


    class ConsoleStringOutput final :
        public Output<std::vector<StringOutputFormat>>
    {
    public:
        explicit ConsoleStringOutput(ForwardedAs<ConsoleDesc> auto&& desc);
        virtual ~ConsoleStringOutput() override;
    private:
        ConsoleStringOutput() = delete;
        ConsoleStringOutput(const ConsoleStringOutput&) = delete;
        ConsoleStringOutput& operator=(const ConsoleStringOutput&) = delete;
        ConsoleStringOutput(ConsoleStringOutput&&) noexcept = delete;
        ConsoleStringOutput& operator=(ConsoleStringOutput&&) noexcept = delete;
    public:
        static std::shared_ptr<ConsoleStringOutput> create(ForwardedAs<ConsoleDesc> auto&& desc);
        virtual void output(const std::vector<StringOutputFormat>& formatted) & override;
    private:
        void initConsole()&;

        void allocateConsole()&;
        void initFont()&;
        void initScreenBuffer()&;
        void initTitle()&;
        void enableVTMode()&;

        void shutdownConsole()&;

        void writeConsole(const StringOutputFormat& formatted) const&;
    private:
        inline static std::mutex createdMutex_;
        inline static bool created_{};

        static constexpr std::string_view vtEnd_{ "\x1b[0m" };

        ConsoleDesc desc_;

        CONSOLE_FONT_INFOEX fontInfoOrig_{};
        CONSOLE_SCREEN_BUFFER_INFO bufferInfoOrig_{};
        std::wstring titleOrig_;
        unsigned long modeOrig_{};

        HANDLE outHandle_{};

        bool consoleAllocated_{};
        bool consoleInitialized_{};

        std::mutex outputMutex_;
    };
}

namespace Clg
{
    ConsoleStringOutput::ConsoleStringOutput(ForwardedAs<ConsoleDesc> auto&& desc) :
        desc_{ std::forward<decltype(desc)>(desc) }
    {
        if (desc_.fontFaceName.empty()) {
            Exception{
                "`desc.fontFaceName` length is empty.",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }

        if (desc_.fontFaceName.length() > LF_FACESIZE) {
            Exception{
                "`desc.fontFaceName` length > LF_FACESIZE.",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }

        initConsole();
    }

    ConsoleStringOutput::~ConsoleStringOutput() {
        shutdownConsole();

        const std::lock_guard lock{ createdMutex_ };
        created_ = false;
    }

    std::shared_ptr<ConsoleStringOutput> ConsoleStringOutput::create(
        ForwardedAs<ConsoleDesc> auto&& desc)
    {
        const std::lock_guard lock{ createdMutex_ };

        if (created_) {
            Exception{
                "`ConsoleStringOutput` class accept only one instance.",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }

        auto ptr = std::make_shared<ConsoleStringOutput>(std::forward<decltype(desc)>(desc));
        created_ = true;

        return std::move(ptr);
    }

    void ConsoleStringOutput::initConsole()& {
        allocateConsole();
        initFont();
        initScreenBuffer();
        initTitle();
        enableVTMode();

        consoleInitialized_ = true;
    }

    void ConsoleStringOutput::allocateConsole()& {
        if (!GetConsoleWindow() && !AttachConsole(ATTACH_PARENT_PROCESS)) {
            if (!AllocConsole()) {
                Exception{
                    "`AllocConsole` failed.",
                    Exception::Throwing::Allow,
                    Exception::FullDescription::Allow
                };
            }
            consoleAllocated_ = true;
        }

        outHandle_ = GetStdHandle(STD_OUTPUT_HANDLE);
        if (!outHandle_ || outHandle_ == INVALID_HANDLE_VALUE) {
            Exception{
                "`GetStdHandle` for STD_OUTPUT_HANDLE failed.",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }
    }

    void ConsoleStringOutput::initFont()& {
        CONSOLE_FONT_INFOEX info{};
        info.cbSize = sizeof(CONSOLE_FONT_INFOEX);
        if (!GetCurrentConsoleFontEx(outHandle_, FALSE, &info)) {
            Exception{
                "`GetCurrentConsoleFontEx` failed.",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }

        fontInfoOrig_ = info;
        info.dwFontSize.X = desc_.fontSizeX;
        info.dwFontSize.Y = desc_.fontSizeY;
        info.FontWeight = desc_.fontWeight;

        Clg::WCharBufferWriter writer{ info.FaceName };

        const auto result = writer.assign(desc_.fontFaceName);
        if (result != Clg::WCharBufferWriter::Result::Success) {
            Exception{
                "`WCharBufferWriter` failed.",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }

        if (!SetCurrentConsoleFontEx(outHandle_, FALSE, &info)) {
            Exception{
                "`SetCurrentConsoleFontEx` failed.",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }
    }

    void ConsoleStringOutput::initScreenBuffer()& {
        CONSOLE_SCREEN_BUFFER_INFO info{};
        if (!GetConsoleScreenBufferInfo(outHandle_, &info)) {
            Exception{
                "`GetConsoleScreenBufferInfo` failed.",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }

        bufferInfoOrig_ = info;
        info.srWindow.Right = static_cast<short>(info.srWindow.Right / 1.2f);
        info.srWindow.Bottom = static_cast<short>(info.srWindow.Bottom / 1.4f);

        if (!SetConsoleWindowInfo(outHandle_, TRUE, &info.srWindow)) {
            Exception{
                "`SetConsoleWindowInfo` failed.",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }
    }

    void ConsoleStringOutput::initTitle()& {
        wchar_t title[MAX_PATH];
        if (!GetConsoleTitleW(title, MAX_PATH)) {
            Exception{
                "`GetConsoleTitleW` failed.",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }

        titleOrig_ = title;

        if (!SetConsoleTitleW(desc_.consoleTitle.c_str())) {
            Exception{
                "`SetConsoleTitleW` failed.",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }
    }

    void ConsoleStringOutput::enableVTMode()& {
        if (desc_.vtEnabled) {
            if (!GetConsoleMode(outHandle_, &modeOrig_)) {
                Exception{
                    "`GetConsoleMode` failed.",
                    Exception::Throwing::Allow,
                    Exception::FullDescription::Allow
                };
            }

            if (!SetConsoleMode(outHandle_, modeOrig_ | ENABLE_VIRTUAL_TERMINAL_PROCESSING)) {
                Exception{
                    "`SetConsoleMode` failed",
                    Exception::Throwing::Allow,
                    Exception::FullDescription::Allow
                };
            }
        }
    }

    void ConsoleStringOutput::shutdownConsole()& {
        if (consoleInitialized_) {
            if (consoleAllocated_) {
                const auto handle = GetConsoleWindow();
                if (!handle) {
                    Exception{
                        "`handle` is nullptr.",
                        Exception::Throwing::Disallow,
                        Exception::FullDescription::Allow
                    };
                }

                if (!PostMessageW(handle, WM_CLOSE, 0, 0)) {
                    Exception{
                        "`PostMessageW` failed.",
                        Exception::Throwing::Disallow,
                        Exception::FullDescription::Allow
                    };
                }

                if (!FreeConsole()) {
                    Exception{
                        "`FreeConsole` failed.",
                        Exception::Throwing::Disallow,
                        Exception::FullDescription::Allow
                    };
                }
            }
            else {
                if (!SetCurrentConsoleFontEx(outHandle_, FALSE, &fontInfoOrig_)) {
                    Exception{
                        "`SetCurrentConsoleFontEx` failed.",
                        Exception::Throwing::Disallow,
                        Exception::FullDescription::Allow
                    };
                }

                if (!SetConsoleWindowInfo(outHandle_, TRUE, &bufferInfoOrig_.srWindow)) {
                    Exception{
                        "`SetConsoleWindowInfo` failed.",
                        Exception::Throwing::Disallow,
                        Exception::FullDescription::Allow
                    };
                }

                if (!SetConsoleTitleW(titleOrig_.c_str())) {
                    Exception{
                        "`SetConsoleTitleW` failed.",
                        Exception::Throwing::Disallow,
                        Exception::FullDescription::Allow
                    };
                }

                if (!SetConsoleMode(outHandle_, modeOrig_)) {
                    Exception{
                        "`SetConsoleMode` failed",
                        Exception::Throwing::Disallow,
                        Exception::FullDescription::Allow
                    };
                }
            }
        }
    }

    void ConsoleStringOutput::output(const std::vector<StringOutputFormat>& formatted)& {
        const std::lock_guard lock{ outputMutex_ };

        for (const auto& item : formatted) {
            if (item.output && !item.output->empty()) {
                writeConsole(item);
            }
        }
    }

    void ConsoleStringOutput::writeConsole(const StringOutputFormat& formatted) const& {
        if (formatted.vtBegin) {
            if (!WriteConsoleA(
                outHandle_,
                formatted.vtBegin->data(),
                static_cast<unsigned int>(formatted.vtBegin->size()),
                nullptr,
                nullptr))
            {
                Exception{
                    "`WriteConsoleA` for the `vtSequence.begin` failed.",
                    Exception::Throwing::Disallow,
                    Exception::FullDescription::Allow
                };
            }
        }

        if (!WriteConsoleA(
            outHandle_,
            formatted.output->data(),
            static_cast<unsigned int>(formatted.output->size()),
            nullptr,
            nullptr))
        {
            Exception{
                "`WriteConsoleA` for the `output` failed.",
                Exception::Throwing::Disallow,
                Exception::FullDescription::Allow
            };
        }

        if (formatted.vtBegin) {
            if (!WriteConsoleA(
                outHandle_,
                vtEnd_.data(),
                static_cast<unsigned int>(vtEnd_.size()),
                nullptr,
                nullptr))
            {
                Exception{
                    "`WriteConsoleA` for the `vtSequence.end` failed.",
                    Exception::Throwing::Disallow,
                    Exception::FullDescription::Allow
                };
            }
        }
    }
}