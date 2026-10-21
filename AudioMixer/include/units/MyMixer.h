#pragma once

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
	template<typename SampleT>
	class MyMixer : public DSP<SampleT>
	{
	protected:
		std::vector<std::atomic<float>> input_gains_;
		std::vector<std::atomic<float>> output_gains_;

	public:
		const Config cfg;
		explicit MyMixer(
			const std::string& unit_name,
			const Config& cfg,
			std::vector<std::unique_ptr<CircularBufferOut<SampleT>>>& inputs,
			std::vector<std::unique_ptr<CircularBufferIn<SampleT>>>& outputs
			);

		size_t inputsCount() const;

		size_t outputsCount() const;

		float getInputGain(const size_t input_index);

		void setInputGain(const size_t input_index, const float gain);

		float getOutputGain(const size_t output_index);

		void setOutputGain(const size_t output_index, const float gain);


	protected:
		void DSPProcedure() noexcept override;


	};

	DECLARE_SUPPORTED_AUDIO_TEMPLATES(MyMixer);

}
