#pragma once

#include <filesystem>


[[nodiscard]] std::string pathToString(std::filesystem::path const& path) noexcept;