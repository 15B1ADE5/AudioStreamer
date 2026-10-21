#pragma once

#include <sys/types.h>

#include <cstdint>
#include <cstring>
#include <format>
#include <string>
#include <stdexcept>
#include <vector>
#include <fstream>

namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// File
	class File
	{
	protected:
		std::fstream file_;

	public:
		const std::string path;
		File(const std::string& path);

		~File();

	};

	class ReadFile : public File
	{
	public:
		ReadFile(const std::string& path);

		ssize_t read(std::vector<std::uint8_t>& data, std::size_t bytes) noexcept;

		std::vector<std::uint8_t> readAndCheckError(std::size_t bytes);


	};

	class WriteFile : public File
	{
	public:
		WriteFile(const std::string& path);

		ssize_t write(const std::vector<std::uint8_t>& data) noexcept;

		void writeAndCheckError(const std::vector<std::uint8_t>& data);

		void flush();

	};
}
