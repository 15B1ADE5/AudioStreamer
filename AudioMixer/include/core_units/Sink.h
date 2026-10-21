#pragma once

/**
 * @file Sink.h
 * @brief Base class for units that consume audio blocks.
 *
 * A Sink reads an input block into reusable storage and delegates handling of that block to a
 * derived class through sinkProcedure().
 */

#include <core/Audio.h>
#include <core/CircularBuffer.h>
#include <core/Unit.h>

#include <memory>
#include <string>

namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// Sink
	/**
	 * @brief Abstract unit that consumes audio blocks.
	 * @tparam SampleT Sample type for consumed blocks.
	 *
	 * The base procedure reads into block_buffer_ and then calls sinkProcedure() to handle the
	 * captured block. Derived sinks should reuse storage and avoid expensive work in time-critical paths.
	 */
	template<typename SampleT>
	class Sink : public Unit
	{
	protected:
		/** @brief Reusable block populated from the input endpoint before sinkProcedure(). */
		Block<SampleT> block_buffer_;

	private:
		std::unique_ptr<CircularBufferOut<SampleT>> in_;

	public:
		/**
		 * @brief Construct a sink and take ownership of its consumer endpoint.
		 * @param unit_name Diagnostic name for this unit.
		 * @param cfg Sample format and input-block configuration.
		 * @param input Endpoint from which blocks are consumed.
		 */
		explicit Sink(
			const std::string& unit_name,
			const Config& cfg,
			std::unique_ptr<CircularBufferOut<SampleT>> input);

	protected:
		/** @brief Handle the most recently read block_buffer_. */
		virtual void sinkProcedure() noexcept = 0;
		/** @brief Read one block, invoke sinkProcedure(), and propagate terminal-block shutdown. */
		void procedure() noexcept override;
	};

	DECLARE_SUPPORTED_AUDIO_TEMPLATES(Sink);
}
