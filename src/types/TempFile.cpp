#include "TempFile.hpp"

#include "DataManager.hpp"
#include "resolvePath.hpp"
#include "pathStyle.hpp"
#include "filePath.hpp"

namespace fs = std::filesystem;


TempFile::TempFile(std::string_view filename) noexcept {
	auto path = fmt::format("{}/{}", DataManager::get()->getArgs().tempDir, filename);

	auto pathOpt = resolvePath(path);
	if (!pathOpt) {
		m_valid = false;
		return;
	}
	m_path = pathOpt.value();

	std::error_code ec;
	fs::create_directories(m_path.parent_path(), ec);
	if (ec) {
		m_valid = false;
		fmt::println(
			fmt::fg(fmt::color::crimson) | fmt::emphasis::bold,
			"-- Error: couldn't create parent directories for path {}", pathStyle(this->getPath())
		);
		return;
	}

	if (!this->getWriteBuf().is_open())
		m_valid = false;
}

TempFile::~TempFile() noexcept {
	if (DataManager::get()->getArgs().dump)
		return;

	std::error_code ec;
	fs::remove(m_path, ec);
	if (ec) {
		fmt::println(
			fmt::fg(fmt::color::yellow) | fmt::emphasis::bold,
			"-- Warning: failed to remove file {}{}{}",
			pathStyle(this->getPath()),
			pathStyle(": ", fmt::color::yellow),
			pathStyle(ec.message(), fmt::color::light_yellow)
		);
	}
}


std::string TempFile::getPath() const noexcept {
	return filePath(m_path);
}

std::filebuf TempFile::getWriteBuf() noexcept {
	std::filebuf ret{};
	if (!ret.open(m_path, std::ios::out | std::ios::binary)) {
		m_valid = false;
		fmt::println(
			fmt::fg(fmt::color::crimson) | fmt::emphasis::bold,
			"-- Error: couldn't open file {}{}",
			pathStyle(this->getPath()),
			pathStyle(" for writing", fmt::color::crimson)
		);
	}

	return ret;
}