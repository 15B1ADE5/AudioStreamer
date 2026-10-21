#pragma once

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
	template<typename SampleT>
	class DSP : public Unit
	{
	protected:
		std::vector<Block<SampleT>> input_buffers_;
		std::vector<Block<SampleT>> output_buffers_;

	private:
		std::vector<std::unique_ptr<CircularBufferOut<SampleT>>> inputs_;
		std::vector<std::unique_ptr<CircularBufferIn<SampleT>>> outputs_;

		std::vector<bool> last_block_captured_from_input;
		bool stop_procedure_started = false;

	public:
		explicit DSP(
			const std::string& unit_name,
			const Config& cfg,
			std::vector<std::unique_ptr<CircularBufferOut<SampleT>>>& inputs,
			std::vector<std::unique_ptr<CircularBufferIn<SampleT>>>& outputs);

	protected:
		virtual void DSPProcedure() noexcept = 0;
		void procedure() noexcept override;
	};

	DECLARE_SUPPORTED_AUDIO_TEMPLATES(DSP);
}
