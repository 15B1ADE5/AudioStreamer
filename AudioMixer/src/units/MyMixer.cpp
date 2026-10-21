#include <units/MyMixer.h>

#include <utility>

using namespace audio;

template<typename SampleT>
MyMixer<SampleT>::MyMixer(
	const std::string& unit_name,
	const Config& cfg,
	std::vector<std::unique_ptr<CircularBufferOut<SampleT>>>& inputs,
	std::vector<std::unique_ptr<CircularBufferIn<SampleT>>>& outputs
)
	: DSP<SampleT>(unit_name, cfg, inputs, outputs)
	, cfg(cfg)
{
	input_gains_ = std::vector<std::atomic<float>>(DSP<SampleT>::input_buffers_.size());
	for(auto& gain : input_gains_)
	{
		gain = 1.f;
	}

	output_gains_ = std::vector<std::atomic<float>>(DSP<SampleT>::output_buffers_.size());
	for(auto& gain : output_gains_)
	{
		gain = 1.f;
	}
}

template<typename SampleT>
size_t MyMixer<SampleT>::inputsCount() const
{
	return input_gains_.size();
}

template<typename SampleT>
size_t MyMixer<SampleT>::outputsCount() const
{
	return output_gains_.size();
}

template<typename SampleT>
float MyMixer<SampleT>::getInputGain(const size_t input_index)
{
	return input_gains_.at(input_index);
}

template<typename SampleT>
void MyMixer<SampleT>::setInputGain(const size_t input_index, const float gain)
{
	input_gains_.at(input_index) = gain;
}

template<typename SampleT>
float MyMixer<SampleT>::getOutputGain(const size_t output_index)
{
	return output_gains_.at(output_index);
}

template<typename SampleT>
void MyMixer<SampleT>::setOutputGain(const size_t output_index, const float gain)
{
	output_gains_.at(output_index) = gain;
}

template<typename SampleT>
void MyMixer<SampleT>::DSPProcedure() noexcept
{
	for(size_t frame = 0; frame < cfg.block_size; ++frame)
	{
		for(size_t ch = 0; ch < cfg.channels_per_frame; ++ch)
		{
			SampleT sample_t = 0;

			for(size_t i = 0; i < input_gains_.size(); ++i)
			{
				sample_t +=	static_cast<SampleT>(
					DSP<SampleT>::input_buffers_[i].sample(frame, ch) * input_gains_[i].load(std::memory_order_relaxed)
				);
			}

			for(size_t i = 0; i < output_gains_.size(); ++i)
			{
				DSP<SampleT>::output_buffers_[i].sample(frame, ch) = static_cast<SampleT>(
					sample_t * output_gains_[i].load(std::memory_order_relaxed)
				);
			}
		}
	}
}

//-------------------------------------------------------------------------------------------------
INSTANTIATE_SUPPORTED_AUDIO_TEMPLATES(audio::MyMixer);
