#pragma once

#include <core/Audio.h>
#include <core/CircularBuffer.h>
#include <core/Unit.h>

#include <core_units/DSP.h>
#include <vector>


namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// DummyDSP
	template<typename SampleT>
	class DummyDSP : public DSP<SampleT>
	{
	public:
		const Config cfg;

		explicit DummyDSP(
			const std::string& unit_name,
			const Config& cfg,
			std::vector<std::unique_ptr<CircularBufferOut<SampleT>>>& inputs,
			std::vector<std::unique_ptr<CircularBufferIn<SampleT>>>& outputs
		)
			: DSP<SampleT>(unit_name, cfg, inputs, outputs)
			, cfg(cfg)
		{
			printf("inputs.size()= %d, outputs.size() = %d", inputs.size(), outputs.size());

		}
	
	protected:
		void DSPProcedure() noexcept override
		{
			for(size_t frame = 0; frame < cfg.block_size; ++frame)
			{
				for(size_t ch = 0; ch < cfg.channels_per_frame; ++ch)
				{
					SampleT sample_t = 0;
					
					for(auto& in : DSP<SampleT>::input_buffers_)
					{
						sample_t += in.sample(frame, ch);
					}

					for(auto& out : DSP<SampleT>::output_buffers_)
					{
						out.sample(frame, ch) = sample_t;
					}
				}
			}
		}

	};
}
