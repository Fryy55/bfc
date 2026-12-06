#pragma once

#include <optional>
#include <filesystem>


[[nodiscard]] std::optional<std::filesystem::path> resolveRelPath(std::string_view relPath) noexcept;