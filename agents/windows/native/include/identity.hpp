#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace sentinel::windows {

class IdentityStore {
public:
    explicit IdentityStore(std::filesystem::path state_directory);
    [[nodiscard]] std::string load_or_create(const std::optional<std::string>& provisioned_id = std::nullopt) const;

private:
    std::filesystem::path state_directory_;
};

}  // namespace sentinel::windows
