#pragma once

#include <atomic>
#include <string>
#include <thread>

namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// Unit
	class Unit
	{
		std::thread thread_;
		std::atomic<bool> stop_requested_ = false;

	protected:
		std::string unit_name_;

		explicit Unit(const std::string& unit_name);

		virtual void procedure() noexcept = 0;

		void loop() noexcept;
		void stop();

	public:
		void start();
		void join_thread();
	};
}
