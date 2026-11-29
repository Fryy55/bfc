#include "pathToString.hpp"


std::string pathToString(std::filesystem::path const& path) noexcept {
	auto u8str = path.u8string();

	return { reinterpret_cast<char*>(u8str.data()), std::size(u8str) };
}