#pragma once

#include <string>

namespace sentinel::events {

inline constexpr char kSchemaVersion[] = "1.0.0";

enum class EventType {
    Process,
    File,
    Network,
    Authentication,
    Detection,
};

enum class Platform {
    Windows,
    Linux,
};

struct Endpoint {
    std::string endpoint_id;
    std::string hostname;
    Platform platform{Platform::Windows};
    std::string platform_version;
};

struct Source {
    std::string name;
    std::string version;
    std::string platform_source;
};

struct EventEnvelope {
    std::string event_id;
    EventType event_type{EventType::Process};
    std::string timestamp;
    Endpoint endpoint;
    Source source;
    // Event-specific adapters provide a UTF-8 JSON object; backend validation is authoritative.
    std::string payload_json;
};

[[nodiscard]] std::string serialize_event(const EventEnvelope& event);

}  // namespace sentinel::events
