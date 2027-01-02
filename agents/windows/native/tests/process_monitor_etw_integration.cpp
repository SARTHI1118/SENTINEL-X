#include "process_monitor.hpp"

#include <Windows.h>

#include <chrono>
#include <iostream>
#include <string>
#include <thread>

int wmain(int argc, wchar_t* argv[]) {
    if (argc > 1 && std::wstring(argv[1]) == L"--child") {
        Sleep(1500);
        return 0;
    }

    sentinel::windows::Logger logger(sentinel::windows::LogLevel::Error);
    sentinel::windows::WindowsEtwProcessSource source;
    sentinel::windows::ProcessMonitor monitor(source, logger, 64);
    if (!monitor.start("etw-integration-test")) {
        std::cout << "SKIP: ETW process session unavailable in this execution context.\n";
        return 77;
    }

    wchar_t exe[MAX_PATH]{};
    if (GetModuleFileNameW(nullptr, exe, MAX_PATH) == 0) { monitor.stop(); return 1; }
    std::wstring command = L"\"" + std::wstring(exe) + L"\" --child";
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(exe, command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                        nullptr, nullptr, &startup, &process)) {
        monitor.stop();
        std::cerr << "CreateProcessW failed for test child.\n";
        return 1;
    }
    const auto pid = process.dwProcessId;
    const auto expected_parent_pid = GetCurrentProcessId();
    bool saw_start = false;
    bool saw_stop = false;
    bool parent_matches = false;
    bool timestamps_serialize = true;
    std::string start_identity;
    std::string stop_identity;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (std::chrono::steady_clock::now() < deadline && !(saw_start && saw_stop)) {
        if (auto event = monitor.pop(); event && event->process.pid == pid) {
            try {
                (void)event->serialize({"etw-integration-test", "etw-test-host",
                    sentinel::events::Platform::Windows, {}});
            } catch (...) { timestamps_serialize = false; }
            if (event->process.started) {
                saw_start = true;
                parent_matches = event->process.parent_pid == expected_parent_pid;
                start_identity = event->process.identity;
            } else {
                saw_stop = true;
                stop_identity = event->process.identity;
            }
        }
        Sleep(20);
    }
    const bool identity_matches = !start_identity.empty() && stop_identity == start_identity;
    WaitForSingleObject(process.hProcess, 5000);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    monitor.stop();
    if (monitor.health().running) {
        std::cerr << "ETW collector did not report shutdown.\n";
        return 1;
    }
    if (!saw_start || !saw_stop || !parent_matches || !timestamps_serialize || !identity_matches) {
        std::cerr << "ETW integration did not validate start, stop, process identity, parent PID, and timestamps.\n";
        return 1;
    }
    const auto health = monitor.health();
    std::cout << "ETW loss counters: events=" << health.etw_events_lost
              << " buffers=" << health.etw_buffers_lost << '\n';
    std::cout << "ETW process start/stop integration passed.\n";
    return 0;
}
