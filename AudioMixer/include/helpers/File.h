#pragma once

#include <cstdint>
#include <cstring>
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
		~File()
		{
			if(!file_.is_open() )
			{
				return;
			}

			// Clear previous EOF/fail state before checking close().
			file_.clear();
			file_.close();
		}
	};

	class ReadFile : public File
	{
	public:
		ReadFile(const std::string& path)
		{
			if(file_.is_open())
			{
				throw std::logic_error("File is already open");
			}
	
			file_.open(path, std::ios::in | std::ios::binary);
	
			if(!file_.is_open() || !file_)
			{
				throw std::runtime_error("Failed to open file: " + path);
			}
		}

		std::vector<std::uint8_t> read(std::size_t bytes) noexcept
		{
			if(bytes == 0)
			{
				return {};
			}
	
			if(bytes > static_cast<std::size_t>(std::numeric_limits<std::streamsize>::max()))
			{
				return {};
			}
	
			std::vector<std::uint8_t> data(bytes);
	
			file_.read(
				reinterpret_cast<char*>(data.data() ),
				static_cast<std::streamsize>(bytes)
			);
	
			if(file_.gcount() != static_cast<std::streamsize>(bytes))
			{
				return {};
			}
	
			return data;
		}

	};

	class WriteFile : public File
	{
	public:
		WriteFile(const std::string& path)
		{
			if(file_.is_open())
			{
				throw std::logic_error("File is already open");
			}
	
			file_.open(path, std::ios::out | std::ios::binary | std::ios::trunc);
	
			if(!file_.is_open() || !file_)
			{
				throw std::runtime_error("Failed to open file: " + path);
			}
		}

		void write(std::vector<std::uint8_t> data) noexcept
		{
			if(data.empty())
			{
				return;
			}
	
			if(data.size() > static_cast<std::size_t>(std::numeric_limits<std::streamsize>::max() ) )
			{
				return;
			}
	
			file_.write(
				reinterpret_cast<const char*>(data.data() ),
				static_cast<std::streamsize>(data.size() )
			);
	
			if(!file_)
			{
				return;
			}
		}
	};	
}
