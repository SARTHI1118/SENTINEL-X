#include "agent_config.hpp"

#include <charconv>
#include <fstream>
#include <set>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace sentinel::windows {
namespace {

[[nodiscard]] std::string trim(std::string value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

[[nodiscard]] long parse_integer(const std::string& value, const char* key) {
    long result{};
    const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), result);
    if (error != std::errc{} || end != value.data() + value.size()) {
        throw std::invalid_argument(std::string("Invalid integer for ") + key);
    }
    return result;
}

[[nodiscard]] std::filesystem::path path_from_utf8(std::string_view value) {
    std::u8string encoded;
    encoded.reserve(value.size());
    for (const unsigned char byte : value) encoded.push_back(static_cast<char8_t>(byte));
    return std::filesystem::path(encoded);
}

}  // namespace

bool is_valid_agent_id(const std::string& value) noexcept {
    if (value.empty() || value.size() > 128) return false;
    for (const unsigned char ch : value) {
        if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
              (ch >= '0' && ch <= '9') || ch == '-' || ch == '_' || ch == '.')) return false;
    }
    return true;
}

bool is_valid_backend_url(const std::string& value) noexcept {
    if (value.empty() || value.size() > 2048 || value.find_first_of(" \t\r\n\\") != std::string::npos ||
        value.find('@') != std::string::npos || value.find('#') != std::string::npos) return false;
    constexpr std::string_view https{"https://"};
    constexpr std::string_view http{"http://"};
    std::string_view remainder;
    bool secure = false;
    if (value.starts_with(https)) {
        secure = true;
        remainder = std::string_view(value).substr(https.size());
    } else if (value.starts_with(http)) {
        remainder = std::string_view(value).substr(http.size());
    } else {
        return false;
    }
    const auto authority_end = remainder.find_first_of("/?");
    const auto authority = remainder.substr(0, authority_end);
    if (authority.empty() || authority.find(':') == 0) return false;
    for (const unsigned char ch : authority) {
        if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
              (ch >= '0' && ch <= '9') || ch == '.' || ch == '-' || ch == ':' || ch == '[' || ch == ']')) return false;
    }
    const auto port_separator = authority.rfind(':');
    if (port_separator != std::string_view::npos && authority.back() != ']') {
        if (authority.find(':') != port_separator) return false;
        const auto port = authority.substr(port_separator + 1);
        if (port.empty()) return false;
        unsigned int port_number{};
        const auto [port_end, port_error] = std::from_chars(port.data(), port.data() + port.size(), port_number);
        if (port_error != std::errc{} || port_end != port.data() + port.size() || port_number == 0 || port_number > 65535) return false;
    }
    if (!secure && authority != "localhost" && authority != "127.0.0.1" && authority != "[::1]") return false;
    return true;
}

const char* log_level_name(LogLevel level) noexcept {
    switch (level) {
        case LogLevel::Error: return "error";
        case LogLevel::Warning: return "warning";
        case LogLevel::Info: return "info";
        case LogLevel::Debug: return "debug";
    }
    return "error";
}

AgentConfig load_config(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) throw std::runtime_error("Unable to open agent configuration file");
    AgentConfig config;
    std::set<std::string> seen;
    std::string line;
    while (std::getline(input, line)) {
        line = trim(std::move(line));
        if (line.empty() || line.front() == '#') continue;
        const auto separator = line.find('=');
        if (separator == std::string::npos) throw std::invalid_argument("Malformed agent configuration line");
        const std::string key = trim(line.substr(0, separator));
        const std::string value = trim(line.substr(separator + 1));
        if (key.empty() || !seen.insert(key).second) throw std::invalid_argument("Empty or duplicate configuration key");
        if (key == "backend_url") config.backend_url = value;
        else if (key == "agent_id") config.agent_id = value;
        else if (key == "log_level") {
            if (value == "error") config.log_level = LogLevel::Error;
            else if (value == "warning") config.log_level = LogLevel::Warning;
            else if (value == "info") config.log_level = LogLevel::Info;
            else if (value == "debug") config.log_level = LogLevel::Debug;
            else throw std::invalid_argument("Invalid log_level; expected error, warning, info, or debug");
        } else if (key == "collection_enabled") {
            if (value == "true") config.collection_enabled = true;
            else if (value == "false") config.collection_enabled = false;
            else throw std::invalid_argument("Invalid collection_enabled; expected true or false");
        } else if (key == "connection_timeout_ms") {
            const long parsed = parse_integer(value, "connection_timeout_ms");
            if (parsed < 100 || parsed > 120000) throw std::invalid_argument("connection_timeout_ms is out of range");
            config.connection_timeout = std::chrono::milliseconds(parsed);
        } else if (key == "health_interval_seconds") {
            const long parsed = parse_integer(value, "health_interval_seconds");
            if (parsed < 1 || parsed > 3600) throw std::invalid_argument("health_interval_seconds is out of range");
            config.health_interval = std::chrono::seconds(parsed);
        } else if (key == "state_directory") {
            if (value.empty()) throw std::invalid_argument("state_directory cannot be empty");
            config.state_directory = path_from_utf8(value);
            if (!config.state_directory.is_absolute()) throw std::invalid_argument("state_directory must be an absolute path");
        } else {
            throw std::invalid_argument("Unknown agent configuration key");
        }
    }
    if (!input.eof()) throw std::runtime_error("Unable to read agent configuration file");
    if (!is_valid_backend_url(config.backend_url)) throw std::invalid_argument("backend_url must be HTTPS (HTTP is allowed only for loopback)");
    if (!config.agent_id.empty() && !is_valid_agent_id(config.agent_id)) throw std::invalid_argument("agent_id contains invalid characters or length");
    return config;
}

}  // namespace sentinel::windows
