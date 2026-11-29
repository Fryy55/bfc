#include "build.hpp"

#include "pathStyle.hpp"
#include "buildSpecific.hpp"
#include "DataManager.hpp"
#include "resolvePath.hpp"
#include "filePath.hpp"

#include <algorithm>


extern "C" {
	extern std::uint8_t const embeddedUtils[];
	extern std::size_t const embeddedUtilsSize;
}

int build() noexcept {
	TempFile compObj{ "bfc-compiled.o" };
	if (!compObj)
		return 1;
	auto compObjPath = compObj.getPath();
	fmt::println("-- Building file {}", pathStyle(compObjPath));

	if (auto ret = buildSpecific(compObj); ret != 0)
		return ret;


	TempFile utilsObj{ "bfc-utils.o" };
	if (!utilsObj)
		return 1;
	auto utilsObjPath = utilsObj.getPath();
	fmt::println("-- Writing a utilities file {}", pathStyle(utilsObjPath));

	utilsObj.getWriteBuf().sputn(TempFile::ptr(embeddedUtils), embeddedUtilsSize);


	auto& args = DataManager::get()->getArgs();
	if (args.dump) {
		fmt::println(
			"-- Dumping object files; paths are {} and {}",
			pathStyle(compObjPath), pathStyle(utilsObjPath)
		);
		return 0;
	}

	std::string command;
	{
		auto linkerString = args.linkerString;
		command.reserve(linkerString.size());

		struct Match final {
			enum Type : std::uint8_t {
				CompObj,
				UtilObj,
				LinkOpts,
				OutExec,

				COUNT
			};

			std::size_t pos;
			Type type;
		};
		std::size_t curPos = 0z;
		std::array<Match, 4z> matches;
		static_assert(matches.size() == Match::COUNT, "Matches array size doesn't equal the number of possible match types");

		while (true) {
			matches[0z] = { .pos=linkerString.find("<COMP_OBJ>", curPos), .type=Match::CompObj };
			matches[1z] = { .pos=linkerString.find("<UTIL_OBJ>", curPos), .type=Match::UtilObj };
			matches[2z] = { .pos=linkerString.find("<LINK_OPT>", curPos), .type=Match::LinkOpts };
			matches[3z] = { .pos=linkerString.find("<OUT_EXEC>", curPos), .type=Match::OutExec };

			std::ranges::sort(
				matches,
				[](Match const& lhs, Match const& rhs) static constexpr noexcept {
					return lhs.pos < rhs.pos;
				}
			);
			Match const& match = matches[0z];

			if (match.pos == std::string_view::npos)
				break;

			std::string_view replace;
			switch (match.type) {
				case Match::CompObj:
					replace = compObjPath;
					break;

				case Match::UtilObj:
					replace = utilsObjPath;
					break;

				case Match::LinkOpts:
					replace = args.linkerOptions;
					break;

				case Match::OutExec:
					replace = args.outFile;
					break;

				default:
					fmt::println(
						fmt::fg(fmt::color::crimson) | fmt::emphasis::bold,
						"-- Error while creating a linker command: invalid match type (#{})",
						std::to_underlying(match.type)
					);
					return 1;
			}

			command.append(linkerString.substr(curPos, match.pos - curPos));
			command.append(replace);
			curPos = match.pos + 10z; // all placeholders are of size 10
		}

		command.append(linkerString.substr(curPos));
	}


	fmt::println("-- Executing the linker command: {}", pathStyle(command, fmt::color::khaki));
	if (auto linkRet = std::system(command.c_str()); linkRet != 0) { // NOLINT(bugprone-command-processor, cert-env33-c)
		fmt::println(
			fmt::fg(fmt::color::crimson) | fmt::emphasis::bold,
			"-- Error while linking the executable: linker returned {}",
			linkRet
		);
		return 1;
	}

	fmt::println(
		"-- Linking finished; final executable: {}",
		pathStyle(filePath(resolvePath(args.outFile).value()))
	);

	return 0;
}