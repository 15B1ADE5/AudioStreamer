#include <core/Unit.h>

#include <cstdio>
#include <format>
#include <stdexcept>
#include <thread>

using namespace audio;


Unit::Unit(const std::string& unit_name)
	: unit_name_(unit_name)
{}

void Unit::loop() noexcept
{
	while (!stop_requested_)
	{
		procedure();
	}
	stop_requested_ = false;

	std::printf("Unit '%s': stopped\n", unit_name_.c_str());
}

void Unit::stop()
{
	std::printf("Unit '%s': stop requested\n", unit_name_.c_str());
	stop_requested_ = true;
}

void Unit::start()
{
	if (thread_.joinable())
	{
		throw std::logic_error(std::format("Failed to start Unit '{}': thread already run", unit_name_));
	}

	thread_ = std::thread(&Unit::loop, this);
	std::printf("Unit '%s': started\n", unit_name_.c_str());
}

void Unit::join_thread()
{
	if (thread_.joinable())
	{
		thread_.join();
	}
}
