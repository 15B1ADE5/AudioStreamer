#pragma once

/**
 * @file File.h
 * @brief Binary file access helpers used by audio backends.
 *
 * ReadFile supports reading a requested number of bytes into a byte vector. WriteFile supports
 * writing byte vectors and explicitly flushing the output stream. read()/write() use ssize_t to
 * report byte counts or a negative error result; checked helpers throw on failed complete I/O.
 */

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
	/** @brief Common base for binary file helpers. */
	class File
	{
	protected:
		std::fstream file_;

	public:
		/** @brief Path supplied when constructing this file helper. */
		const std::string path;
		/** @brief Store the path; derived classes open the file. */
		File(const std::string& path);

		/** @brief Close the file if it is open. */
		~File();

	};

	/** @brief Binary input file wrapper. */
	class ReadFile : public File
	{
	public:
		/** @brief Open path for binary input; throws if opening fails. */
		ReadFile(const std::string& path);

		/**
		 * @brief Read up to bytes into data.
		 * @param data Destination byte vector. The implementation expects storage for the requested bytes.
		 * @param bytes Requested byte count.
		 * @return Bytes read, or a negative value for an error/unsupported request; EOF may yield a short read.
		 */
		ssize_t read(std::vector<std::uint8_t>& data, std::size_t bytes) noexcept;

		/** @brief Read exactly bytes or throw std::runtime_error. */
		std::vector<std::uint8_t> readAndCheckError(std::size_t bytes);


	};

	/** @brief Binary output file wrapper. Opening truncates an existing file. */
	class WriteFile : public File
	{
	public:
		/** @brief Open path for binary output, truncating any existing contents. */
		WriteFile(const std::string& path);

		/** @brief Write all bytes in data; returns byte count or a negative error result. */
		ssize_t write(const std::vector<std::uint8_t>& data) noexcept;

		/** @brief Write all bytes in data or throw std::runtime_error. */
		void writeAndCheckError(const std::vector<std::uint8_t>& data);

		/** @brief Flush buffered output to the underlying stream and update its error state. */
		void flush();

	};
}
