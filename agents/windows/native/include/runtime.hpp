#pragma once

#include "agent_config.hpp"
#include "logger.hpp"

#include <atomic>
#include <string>

namespace sentinel::windows {

enum class AgentState { Starting, Running, Stopping, Stopped, Failed };

struct HealthStatus {
    AgentState state{AgentState::Starting};
    std::string agent_id;
    std::string message;
};

class AgentRuntime {
public:
    AgentRuntime(AgentConfig config, Logger& logger);
    [[nodiscard]] bool start();
    void request_stop() noexcept;
    void run();
    [[nodiscard]] HealthStatus health() const;

private:
    AgentConfig config_;
    Logger& logger_;
    std::atomic<AgentState> state_{AgentState::Starting};
    std::atomic<bool> start_attempted_{false};
    std::string agent_id_;
};

}  // namespace sentinel::windows
