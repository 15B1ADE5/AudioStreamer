#include "core/Audio.h"
#include <backends/PulseAudio.h>

#include <pulse/error.h>
#include <pulse/sample.h>
#include <pulse/simple.h>

#include <algorithm>
#include <cstdio>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <format>

using namespace audio;


pa_sample_format_t paFormatFromSampleType(const SampleType type)
{
	if(type == SampleType::S16)
	{
		return PA_SAMPLE_S16LE;
	}
	else if(type == SampleType::S32)
	{
		return PA_SAMPLE_S32LE;
	}
	throw std::invalid_argument("PulseAudio: only S16 and S32 sample types are currently supported");
}

//-------------------------------------------------------------------------------------------------
// PulseAudioSource

template<typename SampleT>
PulseAudioSource<SampleT>::PulseAudioSource(
	const std::string& unit_name,
	const Config& cfg,
	std::unique_ptr<CircularBufferIn<SampleT>> output
)
	: Source<SampleT>(unit_name, cfg, std::move(output))
{
	ss_ = new pa_sample_spec{
		.format = paFormatFromSampleType(cfg.sample_type),
		.rate = cfg.sample_rate,
		.channels = static_cast<std::uint8_t>(cfg.channels_per_frame)
	};

	stream_ = pa_simple_new(
		NULL,
		"audio_mixer",
		PA_STREAM_RECORD,
		NULL,
		unit_name.c_str(),
		ss_,
		NULL,
		NULL,
		NULL
	);

	if(stream_ == nullptr)
	{
		throw std::runtime_error(std::format("PulseAudioSource: failed to open stream for unit {}'", unit_name) );
	}
}

template<typename SampleT>
PulseAudioSource<SampleT>::~PulseAudioSource()
{
	if(stream_ != nullptr)
	{
		pa_simple_free(stream_);
		stream_ = nullptr;
	}

	if(ss_ != nullptr)
	{
		delete ss_;
		ss_ = nullptr;
	}
}

template<typename SampleT>
void PulseAudioSource<SampleT>::sourceProcedure() noexcept
{
	if(pa_simple_read(
		stream_,
		this->block_buffer_.samples.data(),
		this->block_buffer_.samples.size() * sizeof(SampleT),
		NULL
	) < 0)
	{
		printf("PulseAudioSource: Error while reading\n");
	}
}

//-------------------------------------------------------------------------------------------------
// PulseAudioSink

template<typename SampleT>
PulseAudioSink<SampleT>::PulseAudioSink(
	const std::string& unit_name,
	const Config& cfg,
	std::unique_ptr<CircularBufferOut<SampleT>> input
)
	: Sink<SampleT>(unit_name, cfg, std::move(input) )
{
	ss_ = new pa_sample_spec{
		.format = paFormatFromSampleType(cfg.sample_type),
		.rate = cfg.sample_rate,
		.channels = static_cast<std::uint8_t>(cfg.channels_per_frame)
	};

	stream_ = pa_simple_new(
		NULL,
		"audio_mixer",
		PA_STREAM_PLAYBACK,
		NULL,
		unit_name.c_str(),
		ss_,
		NULL,
		NULL,
		NULL
	);

	if(stream_ == nullptr)
	{
		throw std::runtime_error(std::format("PulseAudioSink: failed to open stream for unit {}'", unit_name) );
	}
}

template<typename SampleT>
PulseAudioSink<SampleT>::~PulseAudioSink()
{
	if(stream_ != nullptr)
	{
		int error = 0;
		if(pa_simple_drain(stream_, &error) < 0)
		{
			printf("PulseAudioSink: failed to drain PA pipe\n");
		}

		pa_simple_free(stream_);
		stream_ = nullptr;
	}

	if(ss_ != nullptr)
	{
		delete ss_;
		ss_ = nullptr;
	}
}

template<typename SampleT>
void PulseAudioSink<SampleT>::sinkProcedure() noexcept
{
	if(playback_failed_)
	{
		return;
	}

	if(pa_simple_write(
		stream_,
		this->block_buffer_.samples.data(),
		this->block_buffer_.samples.size() * sizeof(SampleT),
		NULL
	) < 0)
	{
		printf("PulseAudioSink: Error while writing\n");
		playback_failed_ = true;
	}
}


//-------------------------------------------------------------------------------------------------
INSTANTIATE_SUPPORTED_AUDIO_TEMPLATES(audio::PulseAudioSource);
INSTANTIATE_SUPPORTED_AUDIO_TEMPLATES(audio::PulseAudioSink);
