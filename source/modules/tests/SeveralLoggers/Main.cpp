#include <windows.h>

import Clg.Exception;
import Clg.ExceptionQueue;
import Clg.Test.DebugLogger;
import Clg.Test.NotifyLogger;
import Clg.Test.OtherLogger;

import Clg.FileStringOutput;
import Clg.ConsoleStringOutput;
import Clg.DebugStringOutput;

import std;


void testDebugLogger(std::shared_ptr<Clg::Test::DebugLogger> logger) {
    for (int i{}; i < 100; ++i) {
        logger->success("success text 1");
        logger->success({ "success text {}", 2 });

        logger->warning("warning text 1");
        logger->warning({ "warning text {}", 2 });

        logger->error("error text 1");
        logger->error({ "error text {}", 2 });
    }
}

void testNotifyLogger(std::shared_ptr<Clg::Test::NotifyLogger> logger) {
    for (int i{}; i < 100; ++i) {
        logger->info("info text 1");
        logger->info({ "info text {}", 2 });

        logger->success("success text 1");
        logger->success({ "success text {}", 2 });
    }
}

void testOtherLogger(std::shared_ptr<Clg::Test::OtherLogger> logger) {
    for (int i{}; i < 100; ++i) {
        logger->info("info text 1");
        logger->info({ "info text {}", 2 });
    }
}

void checkExceptionQueue(std::shared_ptr<Clg::ExceptionQueue> exQueue) {
    if (!exQueue->empty()) {
        std::ofstream file{ "Clg queue exception.md" };

        while (const auto pair = exQueue->pop()) {
            try {
                std::rethrow_exception(pair.value().first);
            }
            catch (const std::exception& ex) {
                std::string text;
                std::format_to(std::back_inserter(text), "[Thread id: {}] ", pair.value().second);
                file << text;

                file << ex.what();
            }
            catch (...) {
                Clg::Exception ex{ "Caught unknown/non-standard C++ exception.",
                    Clg::Exception::Throwing::Disallow };

                std::string text;
                std::format_to(std::back_inserter(text), "[Thread id: {}] ", pair.value().second);
                file << text;

                file << ex.fullDescription();
            }
        }
    }
}

int WINAPI wWinMain(
    _In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR lpCmdLine, 
    _In_ int nCmdShow) 
{
    try {
        const auto exQueue = Clg::ExceptionQueue::create();

        auto debugLogger = Clg::Test::DebugLogger::create("DebugLogger", exQueue,
            Clg::Queue::Scheme::Unbound, 2);

        auto notifyLogger = Clg::Test::NotifyLogger::create("NotifyLogger", exQueue,
            Clg::Queue::Scheme::Bound, 256);

        auto otherLogger = Clg::Test::OtherLogger::create("OtherLogger", exQueue,
            Clg::Queue::Scheme::Bound, 32);

        auto console = Clg::ConsoleStringOutput::create(
            Clg::ConsoleDesc{
                .consoleTitle{ L"SeveralLoggers" },
                .fontFaceName{ L"Cascadia Mono" },
                .vtEnabled{ true }
            }
        );

        auto file1 = Clg::FileStringOutput::create("SeveralLoggers1.txt",
            Clg::FileStringOutput::PathType::Relative);
        auto file2 = Clg::FileStringOutput::create("SeveralLoggers2.txt",
            Clg::FileStringOutput::PathType::Relative);

        auto debug = Clg::DebugStringOutput::create();

        {
            const auto entry = static_cast<Clg::Test::DebugLogger::Success*>(debugLogger.get());
            entry->OutputManager::outputs(file1, console);
        }
        {
            const auto entry = static_cast<Clg::Test::DebugLogger::Warning*>(debugLogger.get());
            entry->OutputManager::outputs(file1);
        }
        {
            const auto entry = static_cast<Clg::Test::DebugLogger::Error*>(debugLogger.get());
            entry->OutputManager::outputs(file1, file2, console, debug);
        }

        {
            const auto entry = static_cast<Clg::Test::NotifyLogger::Info*>(notifyLogger.get());
            entry->OutputManager::outputs(file1, console);
        }
        {
            const auto entry = static_cast<Clg::Test::NotifyLogger::Success*>(notifyLogger.get());
            entry->OutputManager::outputs(file1, debug, file2);
        }

        auto start = std::chrono::high_resolution_clock::now();

        std::vector<std::jthread> threads;

        for (int i{}; i < 10; ++i) {
            auto thread1 = std::jthread(&testDebugLogger, debugLogger);
            auto thread2 = std::jthread(&testNotifyLogger, notifyLogger);
            auto thread3 = std::jthread(&testOtherLogger, otherLogger);

            threads.push_back(std::move(thread1));
            threads.push_back(std::move(thread2));
            threads.push_back(std::move(thread3));
        }

        // Test thread-safety when modifying random properties.

        std::this_thread::sleep_for(std::chrono::milliseconds(300));

        {
            const auto entry = static_cast<Clg::Test::DebugLogger::Success*>(debugLogger.get());
            entry->OutputManager::outputs(file2, debug);
        }
        {
            const auto entry = static_cast<Clg::Test::DebugLogger::Warning*>(debugLogger.get());
            entry->OutputManager::outputs();
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(300));

        {
            const auto entry = static_cast<Clg::Test::DebugLogger::Success*>(debugLogger.get());
            const auto field = static_cast<Clg::TypeField*>(entry);
            const auto vtSequence = static_cast<Clg::VTSequence*>(field);
            vtSequence->enable();

            vtSequence->style({
                Clg::VTStyle{
                    .fgColor{.red{ 144 }, .green{ 225 }, .blue{ 145 } },
                    .bgColor{.red{ 50 }, .green{ 20 }, .blue{ 20 } },
                    .effect{ Clg::VTStyle::Effect::Italic }
                }
            });
        }

        {
            const auto entry = static_cast<Clg::Test::DebugLogger::Error*>(debugLogger.get());
            entry->OutputManager::outputs(file2, debug);
        }

        {
            const auto entry = static_cast<Clg::Test::DebugLogger::Success*>(debugLogger.get());
            entry->TimePointField::padding(
                Clg::Padding{ 
                    .spaceAfter{ 3 },
                    .breakAfter{ 2 },
                }
            );
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(200));

        {
            const auto entry = static_cast<Clg::Test::NotifyLogger::Info*>(notifyLogger.get());
            entry->OutputManager::outputs(debug);
        }
        {
            const auto entry = static_cast<Clg::Test::NotifyLogger::Success*>(notifyLogger.get());
            entry->OutputManager::outputs(file1, file1, file1, console, console, debug, debug);
        }

        {
            const auto entry = static_cast<Clg::Test::DebugLogger::Success*>(debugLogger.get());
            const auto field = static_cast<Clg::MessageField*>(entry);
            field->disable();
        }
        {
            const auto entry = static_cast<Clg::Test::DebugLogger::Success*>(debugLogger.get());
            const auto field = static_cast<Clg::TypeField*>(entry);
            field->disable();
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(100));

        {
            const auto entry = static_cast<Clg::Test::DebugLogger::Warning*>(debugLogger.get());
            const auto field = static_cast<Clg::LoggerNameField*>(entry);
            field->disable();
        }

        {
            const auto entry = static_cast<Clg::Test::NotifyLogger::Success*>(notifyLogger.get());
            const auto field = static_cast<Clg::TimePointField*>(entry);
            field->disable();
        }
        {
            const auto entry = static_cast<Clg::Test::NotifyLogger::Info*>(notifyLogger.get());
            const auto field = static_cast<Clg::LoggerNameField*>(entry);
            field->padding(
                Clg::Padding{ 
                    .breakBefore{ 2 },
                    .spaceAfter{ 10 },
                }
            );
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        
        {
            const auto entry = static_cast<Clg::Test::OtherLogger::Info*>(otherLogger.get());
            const auto field = static_cast<Clg::TimePointField*>(entry);
            field->disable();
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(50));

        {
            const auto entry = static_cast<Clg::Test::OtherLogger::Info*>(otherLogger.get());
            entry->OutputManager::outputs(debug, file2);
        }
        {
            const auto entry = static_cast<Clg::Test::OtherLogger::Info*>(otherLogger.get());
            const auto field = static_cast<Clg::MessageField*>(entry);
            field->padding(
                Clg::Padding{ 
                    .breakBefore{ 2 },
                    .spaceBefore{ 2 },
                    .spaceAfter{ 4 },
                    .breakAfter{ 3 },
                }
            );
        }

        {
            const auto entry = static_cast<Clg::Test::DebugLogger::Success*>(debugLogger.get());
            const auto field = static_cast<Clg::MessageField*>(entry);
            field->enable();
        }
        {
            const auto entry = static_cast<Clg::Test::DebugLogger::Success*>(debugLogger.get());
            const auto field = static_cast<Clg::TypeField*>(entry);
            field->enable();
        }
        {
            const auto entry = static_cast<Clg::Test::DebugLogger::Warning*>(debugLogger.get());
            const auto field = static_cast<Clg::MessageField*>(entry);
            const auto vtSequence = static_cast<Clg::VTSequence*>(field);
            vtSequence->enable();
            vtSequence->style({
                Clg::VTStyle{
                    .fgColor{.red{ 144 }, .green{ 144 }, .blue{ 200 } }
                }
            });
        }
      
        {
            const auto entry = static_cast<Clg::Test::NotifyLogger::Success*>(notifyLogger.get());
            const auto field = static_cast<Clg::TypeField*>(entry);
            const auto vtSequence = static_cast<Clg::VTSequence*>(field);
            vtSequence->enable();

            std::this_thread::sleep_for(std::chrono::milliseconds(50));

            vtSequence->style({
                Clg::VTStyle{
                    .fgColor{.red{ 200 }, .green{ 77 }, .blue{ 200 } },
                    .bgColor{.red{ 20 }, .green{ 20 }, .blue{ 20 } },
                }
            });
        }

        {
            const auto entry = static_cast<Clg::Test::OtherLogger::Info*>(otherLogger.get());
            const auto field = static_cast<Clg::MessageField*>(entry);
            const auto vtSequence = static_cast<Clg::VTSequence*>(field);
            vtSequence->enable();
            vtSequence->style({
                Clg::VTStyle{
                    .fgColor{.red{ 144 }, .green{ 144 }, .blue{ 200 } }
                }
            });
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(400));

        {
            const auto entry = static_cast<Clg::Test::NotifyLogger::Success*>(notifyLogger.get());
            const auto field = static_cast<Clg::TypeField*>(entry);
            const auto vtSequence = static_cast<Clg::VTSequence*>(field);
            vtSequence->disable();
        }

        {
            const auto entry = static_cast<Clg::Test::DebugLogger::Error*>(debugLogger.get());
            const auto field = static_cast<Clg::TypeField*>(entry);
            const auto vtSequence = static_cast<Clg::VTSequence*>(field);
            vtSequence->enable();
        }
        {
            const auto entry = static_cast<Clg::Test::DebugLogger::Error*>(debugLogger.get());
            const auto field = static_cast<Clg::MessageField*>(entry);
            const auto vtSequence = static_cast<Clg::VTSequence*>(field);
            vtSequence->enable();
        }

        for (auto& thread : threads) {
            thread.join();
        }

        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> diff = end - start;

        std::this_thread::sleep_for(std::chrono::milliseconds(1000));

        checkExceptionQueue(exQueue);
        const auto valid1 = debugLogger->valid();
        const auto valid2 = notifyLogger->valid();
        const auto valid3 = otherLogger->valid();

        int d = 1;
    }
    catch (const std::exception& ex) {
        std::ofstream file{ "Clg exception.md" };
        file << ex.what();
    }
    catch (...) {
        Clg::Exception ex{ "Caught unknown/non-standard C++ exception.",
            Clg::Exception::Throwing::Disallow };

        std::ofstream file{ "Clg exception.md" };
        file << ex.fullDescription();
    }
    return 0;
}