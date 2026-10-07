#pragma once

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>
#include <cstring>
#include <exception>
#include <type_traits>

namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// Basic Definitions
	typedef std::int8_t s8; 
	typedef std::int16_t s16; 
	typedef std::int32_t s32; 

	enum class SampleType : std::uint8_t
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
		
		SampleType sample_type = SampleType::S32;	// Sample type (size) (per one channel)
		std::size_t channels_per_frame = 1;		// Number of channels per stream (samples per frame)
		std::size_t block_size = 256;				// Number of frames per block
		std::size_t buffer_size = 32;				// Number of blocks per buffer (typically circular)

		template<typename SampleT>
		void checkType() const
		{
			SampleType type = SampleType::S32;

			if(std::is_same_v<SampleT, s32>)
			{
				type = SampleType::S32;
			}
			else if(std::is_same_v<SampleT, s16>)
			{
				type = SampleType::S16;
			}
			else if(std::is_same_v<SampleT, s8>)
			{
				type = SampleType::S8;
			}
			else
			{
				throw std::runtime_error("Unknown SampleT: unable to verify type-configuration correctness");
			}

			if(type != sample_type)
			{
				throw std::runtime_error("Wrong SampleT: type-configuration correctness failed");
			}
		}
	};

	// Frame
	template<typename SampleT>
	struct Frame
	{
		std::vector<SampleT> samples;
		const size_t channels_per_frame;

		explicit Frame(const size_t channels_per_frame)
			: samples(channels_per_frame)
			, channels_per_frame(channels_per_frame)
		{
		}

		explicit Frame(const Config& cfg)
			: Frame(cfg.channels_per_frame)
		{
			cfg.checkType<SampleT>();
		}

		void copySample(SampleT& sample_dst, const size_t channel) const noexcept
		{
			sample_dst = samples[channel];
		}
	};

	// Block
	template<typename SampleT>
	struct Block
	{
		std::vector<SampleT> samples;
		const size_t channels_per_frame;
		const size_t block_size;

		explicit Block(const size_t channels_per_frame, const size_t block_size)
			: samples(channels_per_frame * block_size)
			, channels_per_frame(channels_per_frame)
			, block_size(block_size)
		{}

		explicit Block(const Config& cfg)
			: Block(cfg.channels_per_frame, cfg.block_size)
		{
			cfg.checkType<SampleT>();
		}

		void copyFrame(Frame<SampleT>& frame_dst, const size_t frame) const noexcept
		{
			std::memcpy(
				frame_dst.samples.data(),
				samples.data() + sizeof(SampleT) * channels_per_frame * frame,
				sizeof(SampleT) * channels_per_frame
			);
		}

	};
	
	// Buffer
	template<typename SampleT>
	struct Buffer
	{
		std::vector<SampleT> samples;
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
		{
			cfg.checkType<SampleT>();
		}

		void copyBlock(Block<SampleT>& block_dst, const size_t block) const noexcept
		{
			std::memcpy(
				block_dst.samples.data(),
				samples.data() + sizeof(SampleT) * channels_per_frame * block_size * block,
				sizeof(SampleT) * channels_per_frame * block_size
			);
		}

	};
}
