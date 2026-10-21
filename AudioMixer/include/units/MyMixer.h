#pragma once

/**
 * @file MyMixer.h
 * @brief Gain-controlled multi-input, multi-output mixer.
 *
 * MyMixer applies a linear gain per input, sums the inputs, then applies a linear gain per output.
 * Gain values are shared atomically so a control thread can update them while the DSP thread reads
 * them. This API currently does not document or enforce a particular gain range.
 */

#include <memory>
#include <string>

#include <core/Audio.h>
#include <core/CircularBuffer.h>
#include <core/Unit.h>

#include <core_units/DSP.h>
#include <atomic>
#include <cstddef>
#include <vector>


namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// MyMixer 
	/**
	 * @brief Multi-input, multi-output linear-gain mixer.
	 * @tparam SampleT Supported signed audio sample type.
	 *
	 * Each input is multiplied by its input gain and summed. The sum is then multiplied by each
	 * output gain and written to the corresponding output block. Gain values are stored atomically
	 * to permit concurrent control-thread updates. The class does not currently clamp or validate gains.
	 */
	template<typename SampleT>
	class MyMixer : public DSP<SampleT>
	{
	protected:
		/** @brief Linear gain multiplier for each input. */
		std::vector<std::atomic<float>> input_gains_;
		/** @brief Linear gain multiplier for each output. */
		std::vector<std::atomic<float>> output_gains_;

	public:
		/** @brief Block and channel configuration used by this mixer. */
		const Config cfg;
		/**
		 * @brief Construct a mixer with the specified input and output endpoints.
		 * @param unit_name Diagnostic name for the unit.
		 * @param cfg Sample format and block configuration.
		 * @param inputs Input endpoints; the base DSP takes ownership of their vector contents.
		 * @param outputs Output endpoints; the base DSP takes ownership of their vector contents.
		 */
		explicit MyMixer(
			const std::string& unit_name,
			const Config& cfg,
			std::vector<std::unique_ptr<CircularBufferOut<SampleT>>>& inputs,
			std::vector<std::unique_ptr<CircularBufferIn<SampleT>>>& outputs
			);

		/** @brief Return the number of input gain entries. */
		size_t inputsCount() const;

		/** @brief Return the number of output gain entries. */
		size_t outputsCount() const;

		/** @brief Get an input gain; throws std::out_of_range for an invalid index. */
		float getInputGain(const size_t input_index);

		/** @brief Set an input linear-gain multiplier; the caller is responsible for the desired range. */
		void setInputGain(const size_t input_index, const float gain);

		/** @brief Get an output gain; throws std::out_of_range for an invalid index. */
		float getOutputGain(const size_t output_index);

		/** @brief Set an output linear-gain multiplier; the caller is responsible for the desired range. */
		void setOutputGain(const size_t output_index, const float gain);


	protected:
		/** @brief Apply input gains, sum input blocks, then apply output gains. */
		void DSPProcedure() noexcept override;


	};

	DECLARE_SUPPORTED_AUDIO_TEMPLATES(MyMixer);

}
