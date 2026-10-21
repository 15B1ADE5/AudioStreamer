#pragma once

/**
 * @file Unit.h
 * @brief Base class for threaded processing units.
 *
 * Unit owns a worker thread and repeatedly invokes a derived class's processing procedure
 * until a stop request is observed. The application is responsible for coordinating shutdown
 * and joining units before destroying derived objects.
 */

#include <atomic>
#include <string>
#include <thread>

namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// Unit
	/**
	 * @brief Abstract base for a worker-thread processing unit.
	 *
	 * Call start() to launch the thread. The worker repeatedly calls procedure() until a stop
	 * request is observed. stop() is protected so derived units or their base implementations can
	 * request termination. The owner must request shutdown and join the thread before destruction.
	 */
	class Unit
	{
		std::thread thread_;
		std::atomic<bool> stop_requested_ = false;

	protected:
		/** @brief Human-readable unit name used for diagnostics. */
		std::string unit_name_;

		/** @brief Construct a unit with a diagnostic name. */
		explicit Unit(const std::string& unit_name);

		/** @brief Process one iteration; implementations must not allow exceptions to escape. */
		virtual void procedure() noexcept = 0;

		/** @brief Worker loop executed by the owned thread. */
		void loop() noexcept;
		/** @brief Request worker termination; does not join or interrupt blocking operations. */
		void stop();

	public:
		/** @brief Start the worker thread. Throws std::logic_error if a thread is already joinable. */
		void start();
		/** @brief Wait for the worker thread to finish, if it is joinable. */
		void join_thread();
	};
}
