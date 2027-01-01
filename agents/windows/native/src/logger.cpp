#include "logger.hpp"

#include <chrono>
#include <ctime>
#include <iostream>
#include <sstream>

namespace sentinel::windows {
namespace {

[[nodiscard]] std::string escape_json(std::string_view text) {
    std::string result;
    result.reserve(text.size());
    for (const unsigned char ch : text) {
        switch (ch) {
            case '"': result += "\\\""; break;
            case '\\': result += "\\\\"; break;
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            case '\t': result += "\\t"; break;
            default: if (ch >= 0x20) result.push_back(static_cast<char>(ch));
        }
    }
    return result;
}

[[nodiscard]] std::string utc_now() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t time = std::chrono::system_clock::to_time_t(now);
    std::tm utc{};
    gmtime_s(&utc, &time);
    char buffer[32]{};
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%SZ", &utc);
    return buffer;
}

}  // namespace

Logger::Logger(LogLevel minimum_level) : minimum_level_(minimum_level) {}

void Logger::write(LogLevel level, std::string_view message) {
    if (static_cast<int>(level) > static_cast<int>(minimum_level_)) return;
    std::lock_guard lock(mutex_);
    std::clog << "{\"timestamp\":\"" << utc_now() << "\",\"level\":\"" << log_level_name(level)
              << "\",\"component\":\"windows-agent\",\"message\":\"" << escape_json(message) << "\"}\n";
}

}  // namespace sentinel::windows
