#include "printCompileError.hpp"

#include "DataManager.hpp"
#include "pathToString.hpp"

#include <fmt/color.h>


void printCompileError(std::string_view context, std::string_view error) noexcept {
	auto dm = DataManager::get();
	auto line = dm->getLine();
	auto column = dm->getColumn();
	static CLIArgs const& args = dm->getArgs();

	if (args.cmd) {
		fmt::println(
			fmt::fg(fmt::color::crimson) | fmt::emphasis::bold,
			"-- Error: at line {} column {}: {}",
			line, column, error
		);
	} else {
		fmt::println(
			fmt::fg(fmt::color::crimson) | fmt::emphasis::bold,
			"-- Error: at {}:{}:{}: {}",
			pathToString(std::filesystem::canonical(args.source.value())),
			line, column,
			error
		);
	}

	auto lineStr = fmt::format("{}", line);
	auto lineStrLen = lineStr.size();
	auto contextFillLen = context.size() - 1z;
	fmt::println(
		"    {} | {}\n"
		"    {} | {}{}",
		std::move(lineStr), fmt::styled(context, fmt::bg(fmt::color::black)),
		std::string(lineStrLen, ' '), std::string(contextFillLen, ' '),
		fmt::styled("^", fmt::fg(fmt::color::red) | fmt::emphasis::bold)
	);

	return;
}