#pragma once

#include "agent_config.hpp"
#include "logger.hpp"
#include "process_monitor.hpp"

#include <atomic>
#include <optional>
#include <string>

namespace sentinel::windows {

enum class AgentState { Starting, Running, Stopping, Stopped, Failed };

struct HealthStatus {
    AgentState state{AgentState::Starting};
    std::string agent_id;
    std::string message;
    CollectorHealth process_collector;
};

class AgentRuntime {
public:
    AgentRuntime(AgentConfig config, Logger& logger);
    [[nodiscard]] bool start();
    void request_stop() noexcept;
    void run();
    [[nodiscard]] HealthStatus health() const;
    [[nodiscard]] std::optional<ProcessTelemetry> pop_process_event();
    void report_process_handoff_failure() noexcept;

private:
    AgentConfig config_;
    Logger& logger_;
    std::atomic<AgentState> state_{AgentState::Starting};
    std::atomic<bool> start_attempted_{false};
    std::string agent_id_;
    WindowsEtwProcessSource process_source_;
    ProcessMonitor process_monitor_;
};

}  // namespace sentinel::windows
