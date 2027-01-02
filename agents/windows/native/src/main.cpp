#include "agent_config.hpp"
#include "logger.hpp"
#include "runtime.hpp"

#include <Windows.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <thread>
#include <utility>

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

[[nodiscard]] std::string local_hostname() {
    std::wstring value(256, L'\0');
    DWORD length = static_cast<DWORD>(value.size());
    if (!GetComputerNameW(value.data(), &length)) return "unknown-host";
    value.resize(length);
    const int bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    if (bytes <= 0) return "unknown-host";
    std::string result(static_cast<std::size_t>(bytes), '\0');
    if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), result.data(), bytes, nullptr, nullptr) <= 0) return "unknown-host";
    return result;
}

void write_local_event(sentinel::windows::AgentRuntime& runtime,
                       sentinel::windows::Logger& logger,
                       const std::string& hostname,
                       sentinel::windows::ProcessTelemetry event) {
    try {
        const sentinel::events::Endpoint endpoint{
            event.endpoint_id, hostname, sentinel::events::Platform::Windows, {}};
        const std::string serialized = event.serialize(endpoint);
        std::cout << serialized << '\n';
        std::cout.flush();
        if (!std::cout) {
            runtime.report_process_handoff_failure();
            logger.write(sentinel::windows::LogLevel::Error, "local process telemetry output failed");
        }
    } catch (const std::exception&) {
        runtime.report_process_handoff_failure();
        logger.write(sentinel::windows::LogLevel::Error, "local process telemetry serialization failed");
    }
}

void log_health(sentinel::windows::AgentRuntime& runtime, sentinel::windows::Logger& logger) {
    const auto health = runtime.health().process_collector;
    std::ostringstream message;
    message << "process collector health running=" << (health.running ? "true" : "false")
            << " queue_depth=" << health.buffered_events
            << " events_seen=" << health.events_seen
            << " events_queued=" << health.events_queued
            << " queue_drops=" << health.events_dropped
            << " collection_errors=" << health.collection_errors
            << " etw_events_lost=" << health.etw_events_lost
            << " etw_buffers_lost=" << health.etw_buffers_lost;
    logger.write(sentinel::windows::LogLevel::Info, message.str());
}
}  // namespace

int wmain(int argc, wchar_t* argv[]) {
    try {
        const auto base = local_app_data() / L"SENTINEL-X";
        const auto config_path = argc > 1 ? std::filesystem::path(argv[1]) : base / L"agent.conf";
        auto config = sentinel::windows::load_config(config_path);
        if (config.state_directory.empty()) config.state_directory = base;
        const bool collection_enabled = config.collection_enabled;
        const auto health_interval = config.health_interval;
        sentinel::windows::Logger logger(config.log_level);
        sentinel::windows::AgentRuntime runtime(std::move(config), logger);
        if (!runtime.start()) return 1;
        SetConsoleOutputCP(CP_UTF8);
        std::atomic<bool> output_stop{false};
        std::thread output_worker;
        if (collection_enabled) {
            const std::string hostname = local_hostname();
            output_worker = std::thread([&runtime, &logger, &hostname, &output_stop] {
                while (!output_stop.load()) {
                    if (auto event = runtime.pop_process_event()) {
                        write_local_event(runtime, logger, hostname, std::move(*event));
                    } else {
                        Sleep(20);
                    }
                }
                while (auto event = runtime.pop_process_event()) {
                    write_local_event(runtime, logger, hostname, std::move(*event));
                }
            });
        }
        if (!SetConsoleCtrlHandler(control_handler, TRUE)) {
            logger.write(sentinel::windows::LogLevel::Error, "unable to register graceful shutdown handler");
            runtime.request_stop();
            output_stop.store(true);
            runtime.run();
            if (output_worker.joinable()) output_worker.join();
            return 1;
        }
        logger.write(sentinel::windows::LogLevel::Info, "health state is running");
        auto next_health = std::chrono::steady_clock::now();
        while (!stop_requested.load()) {
            const auto now = std::chrono::steady_clock::now();
            if (now >= next_health) {
                log_health(runtime, logger);
                next_health = now + health_interval;
            }
            Sleep(200);
        }
        runtime.request_stop();
        output_stop.store(true);
        runtime.run();
        if (output_worker.joinable()) output_worker.join();
        log_health(runtime, logger);
        SetConsoleCtrlHandler(control_handler, FALSE);
        return runtime.health().state == sentinel::windows::AgentState::Stopped ? 0 : 1;
    } catch (const std::exception& error) {
        // Configuration errors are sanitized: never echo file contents or URL values.
        std::cerr << "SENTINEL-X Windows agent initialization failed: " << error.what() << '\n';
        return 1;
    }
}
