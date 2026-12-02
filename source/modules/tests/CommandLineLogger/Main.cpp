#include <windows.h>

import Clg.Exception;
import Clg.ExceptionQueue;
import Clg.Test.CommandLineLogger;
import std;


void testLogger(std::shared_ptr<Clg::Test::CommandLineLogger> logger) {
    logger->info("info text 1");
    logger->info({ "info text {}", 2 });

    logger->warning("warning text 1");
    logger->warning({ "warning text {}", 2 });

    logger->error("error text 1");
    logger->error({ "error text {}", 2 });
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
        // In the CommandLineLogger class, we call the `createOutputs` method to create a `file`
        // output, for which we pass `lg1` as the ID of our logger. The `File` class, through
        // its constructor that takes this ID, will then parse the command line by calling
        // the WinAPI function `GetCommandLineW`.
        //
        // In the project settings under Debugging/Command Arguments, we use the following
        // line for testing:
        //
        // --lg1.path = "logs/ap p1 23.log" --lg1.pathType = " Relative " --lg1.flushSize = "20" 
        // --lg1.openMode = "out, trunc, binary"
        //
        // See the `File` class for the list of possible command-line argument values.

        const auto exQueue = Clg::ExceptionQueue::create();

        auto logger = Clg::Test::CommandLineLogger::create("lg1", exQueue);
        testLogger(logger);

        std::this_thread::sleep_for(std::chrono::milliseconds(1000));

        checkExceptionQueue(exQueue);
        const auto valid = logger->valid();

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