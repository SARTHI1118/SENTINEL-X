#include "agent_config.hpp"
#include "identity.hpp"
#include "logger.hpp"
#include "runtime.hpp"

#include <Windows.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

template <typename Operation>
void require_rejected(Operation operation, const char* message) {
    try { operation(); }
    catch (const std::exception&) { return; }
    throw std::runtime_error(message);
}

class TestDirectory {
public:
    TestDirectory() {
        wchar_t root[MAX_PATH]{};
        wchar_t name[MAX_PATH]{};
        if (GetTempPathW(MAX_PATH, root) == 0 || GetTempFileNameW(root, L"sx", 0, name) == 0) {
            throw std::runtime_error("unable to create test directory name");
        }
        DeleteFileW(name);
        path_ = std::filesystem::path(name);
        std::filesystem::create_directories(path_);
    }
    ~TestDirectory() { std::error_code ignored; std::filesystem::remove_all(path_, ignored); }
    [[nodiscard]] const std::filesystem::path& path() const { return path_; }
private:
    std::filesystem::path path_;
};

void write_config(const std::filesystem::path& path, const std::string& content) {
    std::ofstream output(path, std::ios::binary);
    output << content;
    if (!output) throw std::runtime_error("unable to write test configuration");
}

void test_config_validation() {
    TestDirectory directory;
    const auto path = directory.path() / L"agent.conf";
    write_config(path, "backend_url=https://edr.example.test/api/v1\nagent_id=endpoint-01\nlog_level=debug\ncollection_enabled=false\nconnection_timeout_ms=1200\nhealth_interval_seconds=12\n");
    const auto config = sentinel::windows::load_config(path);
    require(config.backend_url == "https://edr.example.test/api/v1", "backend URL not loaded");
    require(config.agent_id == "endpoint-01", "agent ID not loaded");
    require(config.log_level == sentinel::windows::LogLevel::Debug, "logging level not loaded");
    require(config.connection_timeout == std::chrono::milliseconds(1200), "timeout not loaded");
    require(!config.collection_enabled, "collection must default off");

    write_config(path, "backend_url=http://remote.example.test/api\n");
    require_rejected([&] { (void)sentinel::windows::load_config(path); }, "insecure remote URL accepted");
    write_config(path, "backend_url=https://user:secret@example.test/api\n");
    require_rejected([&] { (void)sentinel::windows::load_config(path); }, "credential-bearing URL accepted");
    write_config(path, "connection_timeout_ms=999999\n");
    require_rejected([&] { (void)sentinel::windows::load_config(path); }, "out-of-range timeout accepted");
    write_config(path, "agent_id=bad id\n");
    require_rejected([&] { (void)sentinel::windows::load_config(path); }, "invalid agent ID accepted");
    write_config(path, "unknown_setting=true\n");
    require_rejected([&] { (void)sentinel::windows::load_config(path); }, "unknown configuration key accepted");
    write_config(path, "log_level=info\nlog_level=debug\n");
    require_rejected([&] { (void)sentinel::windows::load_config(path); }, "duplicate configuration key accepted");
    write_config(path, "state_directory=relative\\state\n");
    require_rejected([&] { (void)sentinel::windows::load_config(path); }, "relative state directory accepted");
    const std::string utf8_state_directory = "C:\\lab\\\xC3\xA9";
    write_config(path, "state_directory=" + utf8_state_directory + "\n");
    const auto unicode_config = sentinel::windows::load_config(path);
    std::string roundtrip_path;
    for (const char8_t byte : unicode_config.state_directory.u8string()) {
        roundtrip_path.push_back(static_cast<char>(byte));
    }
    require(roundtrip_path == utf8_state_directory, "UTF-8 state directory encoding changed");
    write_config(path, "log_level=trace\n");
    require_rejected([&] { (void)sentinel::windows::load_config(path); }, "invalid logging level accepted");
    require(sentinel::windows::is_valid_backend_url("http://127.0.0.1:8000/api"), "loopback HTTP should be allowed for development");
}

void test_identity_persistence_and_validation() {
    TestDirectory directory;
    sentinel::windows::IdentityStore store(directory.path());
    const std::string first = store.load_or_create();
    require(sentinel::windows::is_valid_agent_id(first), "generated identity is invalid");
    require(store.load_or_create() == first, "identity changed across restart");
    require_rejected([&] { (void)store.load_or_create(std::string("another-agent")); }, "identity mismatch was accepted");
    TestDirectory provisioned_directory;
    sentinel::windows::IdentityStore provisioned(provisioned_directory.path());
    require(provisioned.load_or_create(std::string("managed-endpoint-7")) == "managed-endpoint-7", "provisioned identity was not stored");
    require_rejected([&] { (void)provisioned.load_or_create(std::string("bad/id")); }, "invalid provisioned identity was accepted");
}

void test_runtime_lifecycle_and_failure() {
    TestDirectory directory;
    sentinel::windows::Logger logger(sentinel::windows::LogLevel::Error);
    sentinel::windows::AgentConfig config;
    config.state_directory = directory.path();
    sentinel::windows::AgentRuntime runtime(config, logger);
    require(runtime.start(), "runtime did not start");
    require(runtime.health().state == sentinel::windows::AgentState::Running, "runtime health is not running");
    require(!runtime.start(), "runtime started twice");
    runtime.request_stop();
    runtime.run();
    require(runtime.health().state == sentinel::windows::AgentState::Stopped, "runtime did not stop gracefully");

    sentinel::windows::AgentConfig bad_config;
    sentinel::windows::AgentRuntime failing(bad_config, logger);
    require(!failing.start(), "runtime started without an identity directory");
    require(failing.health().state == sentinel::windows::AgentState::Failed, "startup failure state missing");
}

void test_logging_is_structured_and_filtered() {
    std::ostringstream captured;
    auto* previous = std::clog.rdbuf(captured.rdbuf());
    sentinel::windows::Logger logger(sentinel::windows::LogLevel::Info);
    logger.write(sentinel::windows::LogLevel::Debug, "filtered");
    logger.write(sentinel::windows::LogLevel::Info, "safe \"status\"");
    std::clog.rdbuf(previous);
    const auto output = captured.str();
    require(output.find("\"component\":\"windows-agent\"") != std::string::npos, "structured component missing");
    require(output.find("safe \\\"status\\\"") != std::string::npos, "log message not escaped");
    require(output.find("filtered") == std::string::npos, "log level filter failed");
}

}  // namespace

int main() {
    try {
        test_config_validation();
        test_identity_persistence_and_validation();
        test_runtime_lifecycle_and_failure();
        test_logging_is_structured_and_filtered();
    } catch (const std::exception& error) {
        std::cerr << "Agent foundation test failure: " << error.what() << '\n';
        return 1;
    }
    std::cout << "Agent foundation checks passed.\n";
    return 0;
}
