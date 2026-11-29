#include "resolveRelPath.hpp"

#include "style.hpp"

namespace fs = std::filesystem;


std::optional<fs::path> resolveRelPath(std::string_view relPath) noexcept {
	std::error_code ec;
	auto ret = fs::weakly_canonical(relPath, ec);

	if (ec) {
		fmt::println(
			fmt::fg(fmt::color::crimson) | fmt::emphasis::bold,
			"-- Error: couldn't access file path {}", style(relPath)
		);

		return std::nullopt;
	} else {
		return ret;
	}
}