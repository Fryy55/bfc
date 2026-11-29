#pragma once

#include <filesystem>


[[nodiscard]] std::optional<std::filesystem::path> resolvePath(std::string_view relPath) noexcept;