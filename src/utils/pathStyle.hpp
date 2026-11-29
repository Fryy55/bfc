#pragma once

#include <fmt/color.h>

#include <optional>


[[nodiscard]] constexpr auto pathStyle(
	auto&& arg,
	std::optional<fmt::color> colorOverride = std::nullopt,
	bool bold = true
) noexcept {
	return fmt::styled(
		std::forward<decltype(arg)>(arg),
		fmt::fg(colorOverride.value_or(fmt::color::slate_gray))
		|
		(bold ? fmt::emphasis::bold : static_cast<fmt::emphasis>(0x0))
	);
}