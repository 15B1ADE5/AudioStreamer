#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>
#include <cstring>

namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// Basic Definitions
	typedef std::int8_t s8; 
	typedef std::int16_t s16; 
	typedef std::int32_t s32; 

	enum class SampleSize : std::uint8_t
	{
		S8 = 8,
		S16 = 16,
		S32 = 32
	};

	inline constexpr std::uint32_t sample_rate_8kHz = 8'000;
	inline constexpr std::uint32_t sample_rate_16kHz = 16000;
	inline constexpr std::uint32_t sample_rate_44_1kHz = 44100;
	inline constexpr std::uint32_t sample_rate_48kHz = 48000;
	inline constexpr std::uint32_t sample_rate_96kHz = 96000;
	
	//-------------------------------------------------------------------------------------------------
	// Basic Audio Types
	
	// Config
	struct Config
	{
		std::uint32_t sample_rate = sample_rate_48kHz;
		
		SampleSize sample_type = SampleSize::S32;	// Sample type (size) (per one channel)
		std::size_t channels_per_frame = 1;		// Number of channels per stream (samples per frame)
		std::size_t block_size = 256;				// Number of frames per block
		std::size_t buffer_size = 32;				// Number of blocks per buffer (typically circular)
	};

	// Frame
	template<typename SampleType>
	struct Frame
	{
		std::vector<SampleType> samples;
		const size_t channels_per_frame;

		explicit Frame(const size_t channels_per_frame)
			: samples(channels_per_frame)
			, channels_per_frame(channels_per_frame)
		{}

		explicit Frame(const Config& cfg)
			: Frame(cfg.channels_per_frame)
		{}

		void copySample(SampleType& sample_dst, const size_t channel) noexcept
		{
			sample_dst = samples[channel];
		}
	};

	// Block
	template<typename SampleType>
	struct Block
	{
		std::vector<SampleType> samples;
		const size_t channels_per_frame;
		const size_t block_size;

		explicit Block(const size_t channels_per_frame, const size_t block_size)
			: samples(channels_per_frame * block_size)
			, channels_per_frame(channels_per_frame)
			, block_size(block_size)
		{}

		explicit Block(const Config& cfg)
			: Block(cfg.channels_per_frame, cfg.block_size)
		{}

		void copyFrame(Frame<SampleType>& frame_dst, const size_t frame) noexcept
		{
			std::memcpy(
				frame_dst.samples.data(),
				samples.data() + sizeof(SampleType) * channels_per_frame * frame,
				sizeof(SampleType) * channels_per_frame
			);
		}

	};
	
	// Buffer
	template<typename SampleType>
	struct Buffer
	{
		std::vector<SampleType> samples;
		const size_t channels_per_frame;
		const size_t block_size;
		const size_t buffer_size;
		
		explicit Buffer(const size_t channels_per_frame, const size_t block_size, const size_t buffer_size)
			: samples(channels_per_frame * block_size * buffer_size)
			, channels_per_frame(channels_per_frame)
			, block_size(block_size)
			, buffer_size(buffer_size)
		{}

		explicit Buffer(const Config& cfg)
			: Buffer(cfg.channels_per_frame, cfg.block_size, cfg.buffer_size)
		{}

		void copyBlock(Block<SampleType>& block_dst, const size_t block) noexcept
		{
			std::memcpy(
				block_dst.samples.data(),
				samples.data() + sizeof(SampleType) * channels_per_frame * block_size * block,
				sizeof(SampleType) * channels_per_frame * block_size
			);
		}

	};
}
