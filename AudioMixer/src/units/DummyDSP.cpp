#include <units/DummyDSP.h>

#include <utility>

using namespace audio;

template<typename SampleT>
DummyDSP<SampleT>::DummyDSP(
	const std::string& unit_name,
	const Config& cfg,
	std::vector<std::unique_ptr<CircularBufferOut<SampleT>>>& inputs,
	std::vector<std::unique_ptr<CircularBufferIn<SampleT>>>& outputs
) 
	: DSP<SampleT>(unit_name, cfg, inputs, outputs)
	, cfg(cfg)
{
	printf("inputs.size()= %zu, outputs.size() = %zu", inputs.size(), outputs.size());
}

template<typename SampleT>
void DummyDSP<SampleT>::DSPProcedure() noexcept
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

//-------------------------------------------------------------------------------------------------
INSTANTIATE_SUPPORTED_AUDIO_TEMPLATES(audio::DummyDSP);
