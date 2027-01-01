#include "identity.hpp"

#include "agent_config.hpp"

#include <Windows.h>
#include <objbase.h>

#include <array>
#include <fstream>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace sentinel::windows {
namespace {

[[nodiscard]] std::string make_uuid() {
    GUID guid{};
    if (CoCreateGuid(&guid) != S_OK) throw std::runtime_error("Unable to generate agent identity");
    std::array<wchar_t, 40> buffer{};
    if (StringFromGUID2(guid, buffer.data(), static_cast<int>(buffer.size())) == 0) {
        throw std::runtime_error("Unable to format generated agent identity");
    }
    std::string id;
    id.reserve(36);
    for (int index = 0; buffer[static_cast<std::size_t>(index)] != L'\0'; ++index) {
        const wchar_t ch = buffer[static_cast<std::size_t>(index)];
        if (ch == L'{' || ch == L'}') continue;
        id.push_back(static_cast<char>(ch));
    }
    for (char& ch : id) if (ch >= 'A' && ch <= 'F') ch = static_cast<char>(ch - 'A' + 'a');
    return id;
}

[[nodiscard]] std::string read_id(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    std::string id;
    if (!input || !std::getline(input, id) || !is_valid_agent_id(id) || id.find_first_of("\r\n") != std::string::npos) {
        throw std::runtime_error("Persisted agent identity is invalid or unreadable");
    }
    char extra{};
    if (input.get(extra)) throw std::runtime_error("Persisted agent identity contains unexpected data");
    return id;
}

}  // namespace

IdentityStore::IdentityStore(std::filesystem::path state_directory)
    : state_directory_(std::move(state_directory)) {
    if (state_directory_.empty()) throw std::invalid_argument("Agent state directory is required");
}

std::string IdentityStore::load_or_create(const std::optional<std::string>& provisioned_id) const {
    if (provisioned_id && !is_valid_agent_id(*provisioned_id)) throw std::invalid_argument("Provisioned agent identity is invalid");
    std::error_code error;
    std::filesystem::create_directories(state_directory_, error);
    if (error) throw std::runtime_error("Unable to create agent state directory");
    const auto path = state_directory_ / L"agent-id";
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                              FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_NOT_CONTENT_INDEXED, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        if (GetLastError() != ERROR_FILE_EXISTS && GetLastError() != ERROR_ALREADY_EXISTS) {
            throw std::runtime_error("Unable to create persisted agent identity");
        }
        const std::string existing = read_id(path);
        if (provisioned_id && existing != *provisioned_id) throw std::runtime_error("Provisioned agent identity does not match persisted identity");
        return existing;
    }

    const std::string id = provisioned_id ? *provisioned_id : make_uuid();
    DWORD written = 0;
    const BOOL write_ok = WriteFile(file, id.data(), static_cast<DWORD>(id.size()), &written, nullptr);
    const BOOL flush_ok = write_ok ? FlushFileBuffers(file) : FALSE;
    CloseHandle(file);
    if (!write_ok || !flush_ok || written != id.size()) {
        DeleteFileW(path.c_str());
        throw std::runtime_error("Unable to persist agent identity");
    }
    return id;
}

}  // namespace sentinel::windows
