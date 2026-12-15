#include "build.hpp"

#include "style.hpp"
#include "buildSpecific.hpp"
#include "DataManager.hpp"
#include "resolveRelPath.hpp"
#include "pathToString.hpp"

#include <algorithm>


extern "C" {
	extern std::uint8_t const embeddedUtils[];
	extern std::size_t const embeddedUtilsSize;

	extern std::uint8_t const embeddedHashtag[];
	extern std::size_t const embeddedHashtagSize;
	extern std::uint8_t const embeddedHashtagStub[];
	extern std::size_t const embeddedHashtagStubSize;
}

int build() noexcept {
	auto& args = DataManager::get()->getArgs();

	TempFile compObj{ "bfc-compiled.o" };
	if (!compObj)
		return 1;
	auto compObjPath = compObj.getPath();
	fmt::println("-- Building file {}", style(compObjPath));

	if (auto ret = buildSpecific(compObj); ret != 0)
		return ret;


	TempFile utilsObj{ "bfc-utils.o" };
	if (!utilsObj)
		return 1;
	auto utilsObjPath = utilsObj.getPath();
	fmt::println("-- Writing a utility file {}", style(utilsObjPath));

	utilsObj.getWriteBuf().sputn(TempFile::ptr(embeddedUtils), embeddedUtilsSize);


	TempFile hashtagObj{ args.fHashtag ? "bfc-ext-hashtag.o" : "bfc-ext-hashtag-stub.o" };
	if (!hashtagObj)
		return 1;
	auto hashtagObjPath = hashtagObj.getPath();
	fmt::println("-- Writing a hashtag extension file {}", style(hashtagObjPath));

	hashtagObj.getWriteBuf().sputn(
		TempFile::ptr(args.fHashtag ? embeddedHashtag : embeddedHashtagStub),
		args.fHashtag ? embeddedHashtagSize : embeddedHashtagStubSize
	);


	std::string utilsObjPaths = fmt::format("{} {}", utilsObjPath, hashtagObjPath);


	if (args.dump) {
		fmt::println(
			"-- Dumping object files; paths are {} {}",
			style(compObjPath), style(utilsObjPaths)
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
				UtilObjs,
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
			matches[1z] = { .pos=linkerString.find("<UTIL_OBJS>", curPos), .type=Match::UtilObjs };
			matches[2z] = { .pos=linkerString.find("<LINK_OPTS>", curPos), .type=Match::LinkOpts };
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
			std::size_t placeholderSize;
			switch (match.type) {
				case Match::CompObj:
					replace = compObjPath;
					placeholderSize = 10z;
					break;

				case Match::UtilObjs:
					replace = utilsObjPaths;
					placeholderSize = 11z;
					break;

				case Match::LinkOpts:
					replace = args.linkerOptions;
					placeholderSize = 11z;
					break;

				case Match::OutExec:
					replace = args.outFile;
					placeholderSize = 10z;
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
			curPos = match.pos + placeholderSize;
		}

		command.append(linkerString.substr(curPos));
	}


	fmt::println("-- Executing the linker command: {}", style(command, fmt::color::khaki));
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
		style(pathToString(resolveRelPath(args.outFile).value()))
	);

	return 0;
}