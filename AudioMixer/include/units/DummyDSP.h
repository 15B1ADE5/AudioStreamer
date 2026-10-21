#pragma once

/**
 * @file DummyDSP.h
 * @brief A simple DSP unit for testing block routing.
 *
 * DummyDSP sums samples from all input blocks and copies the result to each output block. It is
 * intended for testing the processing pipeline rather than production gain-controlled mixing.
 */

#include <memory>
#include <string>

#include <core/Audio.h>
#include <core/CircularBuffer.h>
#include <core/Unit.h>

#include <core_units/DSP.h>
#include <vector>


namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// DummyDSP
	/**
	 * @brief Test DSP that sums all input samples and duplicates the sum to each output.
	 * @tparam SampleT Supported signed audio sample type.
	 */
	template<typename SampleT>
	class DummyDSP : public DSP<SampleT>
	{
	public:
		/** @brief Configuration used to size and iterate over blocks. */
		const Config cfg;
		/**
		 * @brief Construct the DSP with input and output endpoints.
		 * @param unit_name Diagnostic name for the unit.
		 * @param cfg Sample format and block configuration.
		 * @param inputs Input endpoints consumed by the base DSP.
		 * @param outputs Output endpoints consumed by the base DSP.
		 */
		explicit DummyDSP(
			const std::string& unit_name,
			const Config& cfg,
			std::vector<std::unique_ptr<CircularBufferOut<SampleT>>>& inputs,
			std::vector<std::unique_ptr<CircularBufferIn<SampleT>>>& outputs
			);

	
	protected:
		/** @brief Sum corresponding samples from all inputs and write the sum to every output. */
		void DSPProcedure() noexcept override;


	};

	DECLARE_SUPPORTED_AUDIO_TEMPLATES(DummyDSP);

}
