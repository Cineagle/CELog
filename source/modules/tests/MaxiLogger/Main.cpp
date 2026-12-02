#include <windows.h>

import Clg.Exception;
import Clg.ExceptionQueue;
import Clg.Test.MaxiLogger;
import std;


void testLogger(std::shared_ptr<Clg::Test::MaxiLogger> logger) {
    logger->info("info text 1");
    logger->success("success text 1");
    logger->warning("warning text 1");
    logger->error("error text 1");

    logger->lines(2);

    logger->info({ "info text {}", 2 });
    logger->success({ "success text {}", 2 });
    logger->warning({ "warning text {}", 2 });
    logger->error({ "error text {}", 2 });

    logger->lines(2);

    logger->sequence(2, 'A');
    logger->sequence(5, "Repeated ");
    logger->sequence(3, { "Repeated {} times ", 3});

    logger->trace();
    logger->trace("trace with message\n");
    logger->trace({"trace with {} message\n", "formated"});

    const std::size_t value{ 123456789 };

    logger->bytes(&value, sizeof(value));
    logger->bytes("bytes with message\n", &value, sizeof(value));
    logger->bytes({ "bytes with {} message\n", "formated" }, &value, sizeof(value));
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

        auto logger = Clg::Test::MaxiLogger::create("MaxiLogger", exQueue);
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