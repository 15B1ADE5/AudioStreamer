#include <helpers/File.h>

#include <limits>

using namespace audio;

File::File(const std::string& path)
	: path(path)
{}

File::~File()
{
	if(!file_.is_open() )
	{
		return;
	}

	// Clear previous EOF/fail state before checking close().
	file_.clear();
	file_.close();
}

ReadFile::ReadFile(const std::string& path)
 : File(path)
{
	if(file_.is_open())
	{
		throw std::logic_error("File is already open");
	}

	file_.open(path, std::ios::in | std::ios::binary);

	if(!file_.is_open() || !file_)
	{
		throw std::runtime_error(std::format("Failed to open file '{}'", path) );
	}
}

ssize_t ReadFile::read(std::vector<std::uint8_t>& data, std::size_t bytes) noexcept
{
	if(bytes == 0)
	{
		data.clear();
		return 0;
	}

	if(bytes > static_cast<std::size_t>(std::numeric_limits<std::streamsize>::max()))
	{
		return -1;
	}

	data.reserve(bytes);
	file_.read(
		reinterpret_cast<char*>(data.data() ),
		static_cast<std::streamsize>(bytes)
	);

	return static_cast<size_t>(file_.gcount() );
}

std::vector<std::uint8_t> ReadFile::readAndCheckError(std::size_t bytes)
{
	std::vector<std::uint8_t> data(bytes);

	if(this->read(data, bytes) != static_cast<ssize_t>(bytes) )
	{
		throw std::runtime_error(std::format("Filed to read file '{}'", path) );
	}

	return data;
}

WriteFile::WriteFile(const std::string& path)
 : File(path)
{
	if(file_.is_open())
	{
		throw std::logic_error("File is already open");
	}

	file_.open(path, std::ios::out | std::ios::binary | std::ios::trunc);

	if(!file_.is_open() || !file_)
	{
		throw std::runtime_error(std::format("Failed to open file '{}'", path) );
	}
}

ssize_t WriteFile::write(const std::vector<std::uint8_t>& data) noexcept
{
	if(data.empty())
	{
		return 0;
	}

	if(data.size() > static_cast<std::size_t>(std::numeric_limits<std::streamsize>::max() ) )
	{
		return -1;
	}

	file_.write(
		reinterpret_cast<const char*>(data.data() ),
		static_cast<std::streamsize>(data.size() )
	);

	if(!file_)
	{
		return -1;
	}

	return data.size();
}

void WriteFile::writeAndCheckError(const std::vector<std::uint8_t>& data)
{
	auto ret = this->write(data);

	if(ret < 0)
	{
		throw std::runtime_error(std::format("Filed to write file '{}'", path) );
	}
}

void WriteFile::flush()
{
	file_.flush();
}
