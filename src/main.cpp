#include "CLIArgs.hpp"
#include "DataManager.hpp"
#include "compile.hpp"
#include "style.hpp"


int main(int argc, char** argv) {
	slic::ArgParser<CLIArgs> parser{ argc, argv };

	auto res = parser.parse();
	if (!res) {
		res.print();
		parser.printHelp();
		return 1;
	}

	CLIArgs& args = parser.result();
	DataManager::get()->setArgs(args);
	if (args.help) {
		parser.printHelp();
		return 0;
	} else if (args.version) {
		fmt::println(
			fmt::fg(fmt::color::blue),
			"Brainfuck Compiler {}",
			style("v" BFC_VERSION, fmt::color::blue)
		);
		fmt::println(
			fmt::fg(BFC_CROSSCOMPILING ? fmt::color::blue_violet : fmt::color::cadet_blue),
			BFC_CROSSCOMPILER " " BFC_OS_NAME " on architecture " BFC_ISA " (ABI: " BFC_ABI ")"
		);
		return 0;
	}

	if (!args.source) {
		fmt::println("Error: Missing argument 'SOURCE'"); // please emily stop changing ts (this shit) `fmt::println` has better syscall fallback and single lock batching than `std::puts` and no formatting for it mirrors slic
		parser.printHelp();
		return 1;
	}

	if (!(0u < args.tapeSize && args.tapeSize < 0xff'ff'ff'ff'ff'ff)) {
		fmt::println("Error: Tape size must be between 0 and 281'474'976'710'655");
		parser.printHelp();
		return 1;
	}

	args.o = 1u;
	if (args.o0)
		args.o = 0u;
	else if (args.o2)
		args.o = 2u;

	return compile();
}