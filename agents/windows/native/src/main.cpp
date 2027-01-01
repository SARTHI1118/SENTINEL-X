#include "agent_config.hpp"
#include "logger.hpp"
#include "runtime.hpp"

#include <Windows.h>

#include <atomic>
#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace {
std::atomic<bool> stop_requested{false};

BOOL WINAPI control_handler(DWORD control) {
    if (control == CTRL_C_EVENT || control == CTRL_BREAK_EVENT || control == CTRL_CLOSE_EVENT ||
        control == CTRL_SHUTDOWN_EVENT) {
        stop_requested.store(true);
        return TRUE;
    }
    return FALSE;
}

[[nodiscard]] std::filesystem::path local_app_data() {
    const DWORD length = GetEnvironmentVariableW(L"LOCALAPPDATA", nullptr, 0);
    if (length == 0) throw std::runtime_error("LOCALAPPDATA is unavailable");
    std::wstring value(length, L'\0');
    const DWORD copied = GetEnvironmentVariableW(L"LOCALAPPDATA", value.data(), length);
    if (copied == 0 || copied >= length) throw std::runtime_error("Unable to read LOCALAPPDATA");
    value.resize(copied);
    return value;
}
}  // namespace

int wmain(int argc, wchar_t* argv[]) {
    try {
        const auto base = local_app_data() / L"SENTINEL-X";
        const auto config_path = argc > 1 ? std::filesystem::path(argv[1]) : base / L"agent.conf";
        auto config = sentinel::windows::load_config(config_path);
        if (config.state_directory.empty()) config.state_directory = base;
        sentinel::windows::Logger logger(config.log_level);
        sentinel::windows::AgentRuntime runtime(std::move(config), logger);
        if (!runtime.start()) return 1;
        if (!SetConsoleCtrlHandler(control_handler, TRUE)) {
            logger.write(sentinel::windows::LogLevel::Error, "unable to register graceful shutdown handler");
            runtime.request_stop();
            runtime.run();
            return 1;
        }
        logger.write(sentinel::windows::LogLevel::Info, "health state is running");
        while (!stop_requested.load()) Sleep(200);
        runtime.request_stop();
        runtime.run();
        SetConsoleCtrlHandler(control_handler, FALSE);
        return runtime.health().state == sentinel::windows::AgentState::Stopped ? 0 : 1;
    } catch (const std::exception& error) {
        // Configuration errors are sanitized: never echo file contents or URL values.
        std::cerr << "SENTINEL-X Windows agent initialization failed: " << error.what() << '\n';
        return 1;
    }
}
