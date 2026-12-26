#include "event_contract.hpp"

#include <cctype>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace sentinel::events {
namespace {

[[nodiscard]] std::string_view event_type_name(EventType event_type) {
    switch (event_type) {
        case EventType::Process:
            return "process";
        case EventType::File:
            return "file";
        case EventType::Network:
            return "network";
        case EventType::Authentication:
            return "authentication";
        case EventType::Detection:
            return "detection";
    }
    throw std::invalid_argument("Unsupported event type");
}

[[nodiscard]] std::string_view platform_name(Platform platform) {
    switch (platform) {
        case Platform::Windows:
            return "windows";
        case Platform::Linux:
            return "linux";
    }
    throw std::invalid_argument("Unsupported endpoint platform");
}

[[nodiscard]] bool is_uuid(std::string_view value) {
    if (value.size() != 36) {
        return false;
    }
    for (std::size_t index = 0; index < value.size(); ++index) {
        if (index == 8 || index == 13 || index == 18 || index == 23) {
            if (value[index] != '-') {
                return false;
            }
        } else if (!std::isxdigit(static_cast<unsigned char>(value[index]))) {
            return false;
        }
    }
    return true;
}

[[nodiscard]] bool has_rfc3339_shape(std::string_view value) {
    static const std::regex timestamp_pattern(
        R"(^[0-9]{4}-[0-9]{2}-[0-9]{2}T[0-9]{2}:[0-9]{2}:[0-9]{2}(\.[0-9]+)?(Z|[+-][0-9]{2}:[0-9]{2})$)"
    );
    return std::regex_match(value.begin(), value.end(), timestamp_pattern);
}

[[nodiscard]] std::string json_string(std::string_view value) {
    std::ostringstream output;
    output << '"';
    for (const unsigned char character : value) {
        switch (character) {
            case '"':
                output << "\\\"";
                break;
            case '\\':
                output << "\\\\";
                break;
            case '\b':
                output << "\\b";
                break;
            case '\f':
                output << "\\f";
                break;
            case '\n':
                output << "\\n";
                break;
            case '\r':
                output << "\\r";
                break;
            case '\t':
                output << "\\t";
                break;
            default:
                if (character < 0x20) {
                    constexpr char hex[] = "0123456789abcdef";
                    output << "\\u00" << hex[character >> 4] << hex[character & 0x0f];
                } else {
                    output << static_cast<char>(character);
                }
        }
    }
    output << '"';
    return output.str();
}

[[nodiscard]] std::string optional_string_property(
    std::string_view property_name,
    const std::string& value
) {
    if (value.empty()) {
        return {};
    }
    return "," + json_string(property_name) + ":" + json_string(value);
}

void validate(const EventEnvelope& event) {
    if (!is_uuid(event.event_id)) {
        throw std::invalid_argument("event_id must use UUID syntax");
    }
    if (!has_rfc3339_shape(event.timestamp)) {
        throw std::invalid_argument("timestamp must use RFC 3339 date-time syntax");
    }
    if (event.endpoint.endpoint_id.empty() || event.endpoint.hostname.empty()) {
        throw std::invalid_argument("endpoint identity and hostname are required");
    }
    if (event.source.name.empty()) {
        throw std::invalid_argument("event source name is required");
    }
    const auto first = event.payload_json.find_first_not_of(" \t\r\n");
    const auto last = event.payload_json.find_last_not_of(" \t\r\n");
    if (first == std::string::npos || event.payload_json[first] != '{' || event.payload_json[last] != '}') {
        throw std::invalid_argument("event-specific payload must be a serialized JSON object");
    }
}

}  // namespace

std::string serialize_event(const EventEnvelope& event) {
    validate(event);
    const std::string_view event_type = event_type_name(event.event_type);
    std::ostringstream output;
    output << "{\"schema_version\":" << json_string(kSchemaVersion)
           << ",\"event_id\":" << json_string(event.event_id)
           << ",\"event_type\":" << json_string(event_type)
           << ",\"timestamp\":" << json_string(event.timestamp)
           << ",\"endpoint\":{\"endpoint_id\":" << json_string(event.endpoint.endpoint_id)
           << ",\"hostname\":" << json_string(event.endpoint.hostname)
           << ",\"platform\":" << json_string(platform_name(event.endpoint.platform))
           << optional_string_property("platform_version", event.endpoint.platform_version)
           << "},\"source\":{\"name\":" << json_string(event.source.name)
           << optional_string_property("version", event.source.version)
           << optional_string_property("platform_source", event.source.platform_source)
           << "}," << json_string(event_type) << ':' << event.payload_json << '}';
    return output.str();
}

}  // namespace sentinel::events
