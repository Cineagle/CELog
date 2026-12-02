module;
#include <windows.h>

export module Clg.DebugStringOutput;
export import Clg.Output;
export import Clg.StringOutputFormat;
export import Clg.Exception;
export import std;


export namespace Clg
{
    class DebugStringOutput final :
        public Output<std::vector<StringOutputFormat>>
    {
    public:
        DebugStringOutput() = default;
        virtual ~DebugStringOutput() override;
    private:
        DebugStringOutput(const DebugStringOutput&) = delete;
        DebugStringOutput& operator=(const DebugStringOutput&) = delete;
        DebugStringOutput(DebugStringOutput&&) noexcept = delete;
        DebugStringOutput& operator=(DebugStringOutput&&) noexcept = delete;
    public:
        static std::shared_ptr<DebugStringOutput> create();
        virtual void output(const std::vector<StringOutputFormat>& formatted) & override;
    private:
        inline static std::mutex createdMutex_;
        inline static bool created_{};

        std::mutex outputMutex_;
    };
}

namespace Clg
{
    DebugStringOutput::~DebugStringOutput() {
        const std::lock_guard lock{ createdMutex_ };
        created_ = false;
    }

    std::shared_ptr<DebugStringOutput> DebugStringOutput::create() {
        const std::lock_guard lock{ createdMutex_ };

        if (created_) {
            Exception{
                "`DebugStringOutput` class accept only one instance.",
                Exception::Throwing::Allow,
                Exception::FullDescription::Allow
            };
        }

        auto ptr = std::make_shared<DebugStringOutput>();
        created_ = true;

        return std::move(ptr);
    }

    void DebugStringOutput::output(const std::vector<StringOutputFormat>& formatted)& {
        const std::lock_guard lock{ outputMutex_ };

        for (const auto& item : formatted) {
            if (item.output && !item.output.value().empty()) {
                OutputDebugStringA(item.output.value().c_str());
            }
        }
    }
}