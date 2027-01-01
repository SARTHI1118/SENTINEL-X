#pragma once

#include "agent_config.hpp"

#include <mutex>
#include <string_view>

namespace sentinel::windows {

class Logger {
public:
    explicit Logger(LogLevel minimum_level);
    void write(LogLevel level, std::string_view message);

private:
    LogLevel minimum_level_;
    std::mutex mutex_;
};

}  // namespace sentinel::windows
