#pragma once

/**
 * @file DSP.h
 * @brief Base class for block-based digital signal processing units.
 *
 * DSP receives blocks from input endpoints, invokes a derived processing operation, and sends
 * produced blocks to output endpoints. Input and output blocks use the same SampleT type and
 * the dimensions supplied by Config.
 */

#include <core/Audio.h>
#include <core/CircularBuffer.h>
#include <core/Unit.h>

#include <memory>
#include <string>
#include <vector>

namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// DSP
	/**
	 * @brief Abstract unit that transforms input blocks into output blocks.
	 * @tparam SampleT Sample type used by all input and output blocks.
	 *
	 * The base procedure reads from all non-finished inputs, invokes DSPProcedure(), and writes
	 * resulting output blocks. Implementations access reusable blocks through input_buffers_ and
	 * output_buffers_.
	 */
	template<typename SampleT>
	class DSP : public Unit
	{
	protected:
		/** @brief Reusable input block, one entry per input endpoint. */
		std::vector<Block<SampleT>> input_buffers_;
		/** @brief Reusable output block, one entry per output endpoint. */
		std::vector<Block<SampleT>> output_buffers_;

	private:
		std::vector<std::unique_ptr<CircularBufferOut<SampleT>>> inputs_;
		std::vector<std::unique_ptr<CircularBufferIn<SampleT>>> outputs_;

		std::vector<bool> last_block_captured_from_input;
		bool stop_procedure_started = false;

	public:
		/**
		 * @brief Construct a DSP unit using the supplied input/output endpoints and stream configuration.
		 * @param unit_name Diagnostic name for this unit.
		 * @param cfg Format and block configuration for all input/output blocks.
		 * @param inputs Input endpoints; ownership is moved from this vector by the implementation.
		 * @param outputs Output endpoints; ownership is moved from this vector by the implementation.
		 */
		explicit DSP(
			const std::string& unit_name,
			const Config& cfg,
			std::vector<std::unique_ptr<CircularBufferOut<SampleT>>>& inputs,
			std::vector<std::unique_ptr<CircularBufferIn<SampleT>>>& outputs);

	protected:
		/** @brief Process the current set of input buffers and fill output_buffers_. */
		virtual void DSPProcedure() noexcept = 0;
		/** @brief Perform one block acquisition, processing, and output iteration. */
		void procedure() noexcept override;
	};

	DECLARE_SUPPORTED_AUDIO_TEMPLATES(DSP);
}
