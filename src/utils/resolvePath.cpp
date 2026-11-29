#include "resolvePath.hpp"

#include "pathStyle.hpp"

namespace fs = std::filesystem;


std::optional<fs::path> resolvePath(std::string_view relPath) noexcept {
	std::error_code ec;
	auto ret = fs::weakly_canonical(relPath, ec);

	if (ec) {
		fmt::println(
			fmt::fg(fmt::color::crimson) | fmt::emphasis::bold,
			"-- Error: couldn't access file path {}", pathStyle(relPath)
		);

		return std::nullopt;
	} else {
		return ret;
	}
}