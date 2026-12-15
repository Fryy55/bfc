#pragma once

#include <slic.hpp>


struct CLIArgs final {
	std::optional<std::string_view> source;

	std::string_view outFile{ "./a.out" };
	std::string_view linkerString{ "ld <COMP_OBJ> <UTIL_OBJS> <LINK_OPTS> -o <OUT_EXEC>" };
	std::string_view linkerOptions{ "-pie -no-dynamic-linker -z noexecstack" };
	std::string_view tempDir{ "/tmp" };
	std::uint64_t tapeSize = 32'768u;
	bool o0 = false;
	bool o1 = false;
	bool o2 = false;
	std::uint8_t o;
	bool fHashtag = false;
	bool fMiddle = false;
	bool fNoTapeWrap = false;
	bool inlineCalls = false;
	bool help = false;
	bool version = false;
	bool cmd = false;
	bool dump = false;
	bool debugPrints = false;
	bool silentFail = false;

	static constexpr std::string_view Description{ "Brainfuck Compiler" };
	static constexpr std::tuple Options{
		slic::Option{ "--help", "-h", &CLIArgs::help, "Show help" },
		slic::Option{ "--version", "-v", &CLIArgs::version, "Show version info" },
		slic::Option{ "--tape-size", "-t", &CLIArgs::tapeSize, "Tape size to use (default 32768 bytes)" },
		slic::Option{ "-O0", &CLIArgs::o0, "Disable all optimizations" },
		slic::Option{ "-O1", &CLIArgs::o1, "Enable dead code elimination optimizations when possible (default)" },
		slic::Option{ "-O2", &CLIArgs::o2, "Enable all -O1 optimizations + instruction collapsing (e.g. consecutive `+`s become a single add instruction)" },
		slic::Option{ "--inline-calls", "-i", &CLIArgs::inlineCalls, "Inline data pointer bound checks and input/output calls. Removes their call overhead but may significantly increase binary size" },
		slic::Option{ "-fhashtag", &CLIArgs::fHashtag, "Enable debug prints extension" },
		slic::Option{ "-fmiddle", &CLIArgs::fMiddle, "Enable middle of the tape extension" },
		slic::Option{ "-fno-tape-wrap", &CLIArgs::fNoTapeWrap, "Disable tape wrapping" },
		slic::Option{ "--cli-source", "-c", &CLIArgs::cmd, "Read source code directly from the command string instead of the file specified by that string" },
		slic::Option{ "--linker-string", "-L", &CLIArgs::linkerString, "Linker string to use for the final executable; can use placeholders from the default string (default `ld <COMP_OBJ> <UTIL_OBJS> <LINK_OPTS> -o <OUT_EXEC>`)" },
		slic::Option{ "--linker-options", "-l", &CLIArgs::linkerOptions, "Options passed to the linker (default `-pie -no-dynamic-linker -z noexecstack`)" },
		slic::Option{ "--output", "-o", &CLIArgs::outFile, "Output file name (default `a.out`)" },
		slic::Option{ "--dump", "-d", &CLIArgs::dump, "Dump object files post compilation instead of linking them" },
		slic::Option{ "--silent-fail", "-s", &CLIArgs::silentFail, "Make the final executable silently fail on tape (de)allocation failures instead of writing to console" },
		slic::Option{ "--tmp-dir", "-T", &CLIArgs::tempDir, "Directory to use for temporary object files storage (default `/tmp`)" },
		slic::Option{ "--debug-prints", &CLIArgs::debugPrints, "Print debug data for optimization passes. Mainly useful for the development of the compiler itself" },
		slic::Arg{ "SOURCE", &CLIArgs::source, "Source file/string" }
	};
};