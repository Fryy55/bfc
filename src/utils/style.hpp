#pragma once

#include <fmt/color.h>


[[nodiscard]] constexpr auto style(
	auto&& arg,
	fmt::color colorOverride = fmt::color::slate_gray,
	bool bold = true
) noexcept {
	return fmt::styled(
		std::forward<decltype(arg)>(arg),
		fmt::fg(colorOverride)
		|
		(bold ? fmt::emphasis::bold : static_cast<fmt::emphasis>(0x0))
	);
}