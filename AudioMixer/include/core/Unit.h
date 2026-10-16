#pragma once

#include <core/Audio.h>
#include <core/CircularBuffer.h>

#include <string>
#include <atomic>
#include <stdexcept>
#include <format>
#include <thread>

#include <stdint.h>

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
		
		explicit Unit(const std::string& unit_name)
			: unit_name_(unit_name)
		{}

		virtual void procedure() noexcept =0;
		
		void loop() noexcept
		{
			while(!stop_requested_)
			{
				procedure();
			}
			stop_requested_ = false;

			printf("Unit '%s': stopped\n", unit_name_.c_str() );
		}

		void stop()
		{
			printf("Unit '%s': stop requested\n", unit_name_.c_str() );

			stop_requested_ = true;
		}

	public:
		void start()
		{
			if(thread_.joinable() )
			{
				throw std::logic_error(std::format("Failed to start Unit '{}': thread already run", unit_name_) );
			}
			
			thread_ = std::thread(&Unit::loop, this);
			
			printf("Unit '%s': started\n", unit_name_.c_str() );
		}

		void join_thread()
		{
			if(thread_.joinable() )
			{
				thread_.join();
			}
		}

	};
}

