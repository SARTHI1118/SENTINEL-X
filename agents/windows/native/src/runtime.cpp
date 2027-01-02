#include "runtime.hpp"

#include "identity.hpp"

#include <chrono>
#include <optional>
#include <thread>
#include <utility>

namespace sentinel::windows {

AgentRuntime::AgentRuntime(AgentConfig config, Logger& logger)
    : config_(std::move(config)), logger_(logger), process_monitor_(process_source_, logger_) {}

bool AgentRuntime::start() {
    if (start_attempted_.exchange(true)) return false;
    try {
        agent_id_ = IdentityStore(config_.state_directory).load_or_create(
            config_.agent_id.empty() ? std::nullopt : std::optional<std::string>{config_.agent_id});
        if (config_.collection_enabled && !process_monitor_.start(agent_id_)) {
            logger_.write(LogLevel::Error, "process collector did not start; see collector health for details");
        }
        state_.store(AgentState::Running);
        logger_.write(LogLevel::Info, config_.collection_enabled
            ? "agent started with process collection enabled" : "agent started with process collection disabled");
        return true;
    } catch (const std::exception&) {
        state_.store(AgentState::Failed);
        logger_.write(LogLevel::Error, "agent startup failed while initializing local identity");
        return false;
    }
}

void AgentRuntime::request_stop() noexcept {
    const AgentState current = state_.load();
    if (current == AgentState::Running || current == AgentState::Starting) {
        state_.store(AgentState::Stopping);
        process_monitor_.stop();
    }
}

void AgentRuntime::run() {
    if (state_.load() != AgentState::Running) return;
    while (state_.load() == AgentState::Running) {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
    if (state_.load() == AgentState::Stopping) {
        logger_.write(LogLevel::Info, "agent shutdown requested");
        state_.store(AgentState::Stopped);
        logger_.write(LogLevel::Info, "agent stopped");
    }
}

HealthStatus AgentRuntime::health() const {
    const auto current = state_.load();
    std::string message;
    switch (current) {
        case AgentState::Starting: message = "starting"; break;
        case AgentState::Running: message = config_.collection_enabled ? "running; process collection configured" : "running; collection disabled"; break;
        case AgentState::Stopping: message = "stopping"; break;
        case AgentState::Stopped: message = "stopped"; break;
        case AgentState::Failed: message = "startup failed"; break;
    }
    return {current, agent_id_, std::move(message), process_monitor_.health()};
}

std::optional<ProcessTelemetry> AgentRuntime::pop_process_event() { return process_monitor_.pop(); }
void AgentRuntime::report_process_handoff_failure() noexcept { process_monitor_.report_handoff_failure(); }

}  // namespace sentinel::windows
