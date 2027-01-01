#pragma once

#include <chrono>
#include <filesystem>
#include <string>

namespace sentinel::windows {

enum class LogLevel { Error, Warning, Info, Debug };

struct AgentConfig {
    std::string backend_url{"https://localhost:8000/api/v1"};
    std::string agent_id;
    LogLevel log_level{LogLevel::Info};
    bool collection_enabled{false};
    std::chrono::milliseconds connection_timeout{5000};
    std::chrono::seconds health_interval{30};
    std::filesystem::path state_directory;
};

// Strict key=value configuration. Unknown keys, duplicates, and invalid values fail closed.
[[nodiscard]] AgentConfig load_config(const std::filesystem::path& path);
[[nodiscard]] bool is_valid_agent_id(const std::string& value) noexcept;
[[nodiscard]] bool is_valid_backend_url(const std::string& value) noexcept;
[[nodiscard]] const char* log_level_name(LogLevel level) noexcept;

}  // namespace sentinel::windows
