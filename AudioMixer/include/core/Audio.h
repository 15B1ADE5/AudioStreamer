#pragma once

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>
#include <cstring>
#include <exception>
#include <type_traits>

#include <stdio.h>

namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// Basic Definitions
	typedef std::int8_t s8;
	typedef std::int16_t s16;
	typedef std::int32_t s32;

#define DECLARE_SUPPORTED_AUDIO_TEMPLATES(Class) \
	extern template class Class<audio::s8>; \
	extern template class Class<audio::s16>; \
	extern template class Class<audio::s32>;

#define INSTANTIATE_SUPPORTED_AUDIO_TEMPLATES(Class) \
	template class Class<audio::s8>; \
	template class Class<audio::s16>; \
	template class Class<audio::s32>;


	enum class SampleType : std::uint8_t
	{
		S8 = 8,
		S16 = 16,
		S32 = 32
	};

	static inline bool checkSampleTypeEnum(std::uint8_t value)
	{
		switch(static_cast<SampleType>(value) )
		{
		case SampleType::S8:
		case SampleType::S16:
		case SampleType::S32:
			return true;
		}
		return false;
	}

	static inline std::size_t sizeOfSample(const SampleType type)
	{
		switch (type)
		{
		case SampleType::S8:
			return sizeof(s8);
		case SampleType::S16:
			return sizeof(s16);
		case SampleType::S32:
			return sizeof(s32);
		}
		return 0;
	}

	static inline SampleType typeOfSample(std::size_t sample_size)
	{
		switch (sample_size)
		{
		case 1:
			return SampleType::S8;
		case 2:
			return SampleType::S16;
		case 4:
			return SampleType::S32;
		default:
			throw std::runtime_error("Unknown Sample Type: sample size unsupported");
		}	
	}

	template<typename SampleT>
	void checkType(const SampleType type)
	{ 
		SampleType type_t = SampleType::S32;
		if(std::is_same_v<SampleT, s32>)
		{
			type_t = SampleType::S32;
		}
		else if(std::is_same_v<SampleT, s16>)
		{
			type_t = SampleType::S16;
		}
		else if(std::is_same_v<SampleT, s8>)
		{
			type_t = SampleType::S8;
		}
		else 
		{
			throw std::runtime_error("Unknown SampleT: unable to verify type-configuration correctness");
		}
		if(type_t != type)
		{
			throw std::runtime_error("Wrong SampleT: type-configuration correctness failed");
		}
	}

	template<typename SampleInT, typename SampleOutT>
	SampleOutT rescaleSample(const SampleInT in)
	{
		if(sizeof(SampleInT) == sizeof(SampleOutT) )
		{
			return static_cast<SampleOutT>(in);
		}
		else if(sizeof(SampleInT) < sizeof(SampleOutT) )
		{
			return static_cast<SampleOutT>(in) * (sizeof(SampleOutT) / sizeof(SampleInT) );
		}
		else
		{
			return static_cast<SampleOutT>(in / (sizeof(SampleInT) / sizeof(SampleOutT) ) );
		}
	}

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
		SampleType sample_type = SampleType::S32;	// Sample type
		std::size_t sample_size = sizeof(s32);		// Sample size (in bytes)
		std::size_t channels_per_frame = 1;			// Number of channels per stream (samples per frame)
		std::size_t block_size = 256;				// Number of frames per block
		std::size_t buffer_size = 32;				// Number of blocks per buffer (typically circular)

		Config(const Config&) = default;

		explicit Config(
			std::uint32_t sample_rate = sample_rate_48kHz,
			SampleType sample_type = SampleType::S32,
			std::size_t channels_per_frame = 1,
			std::size_t block_size = 256,
			std::size_t buffer_size = 32
		)
			: sample_rate(sample_rate)
			, sample_type(sample_type)
			, sample_size(sizeOfSample(sample_type) )
			, channels_per_frame(channels_per_frame)
			, block_size(block_size)
			, buffer_size(buffer_size)
		{}

		explicit Config(
			std::uint32_t sample_rate,
			std::size_t sample_size = sizeof(s32),
			std::size_t channels_per_frame = 1,
			std::size_t block_size = 256,
			std::size_t buffer_size = 32
		)
			: sample_rate(sample_rate)
			, sample_type(typeOfSample(sample_size) )
			, sample_size(sample_size)
			, channels_per_frame(channels_per_frame)
			, block_size(block_size)
			, buffer_size(buffer_size)
		{}

	};

	// Frame
	template<typename SampleT>
	struct Frame
	{
		std::vector<SampleT> samples;
		// const size_t channels_per_frame;
		size_t channels_per_frame; // dirty fix to allow TSCodec recreate Frame

//		Frame(const Frame&) = default;

		explicit Frame(const size_t channels_per_frame)
			: samples(channels_per_frame)
			, channels_per_frame(channels_per_frame)
		{
		}

		explicit Frame(const Config& cfg)
			: Frame(cfg.channels_per_frame)
		{
			checkType<SampleT>(cfg.sample_type);
		} 
 
		void copyIn(const SampleT& src_sample, const size_t channel) noexcept
		{ 
			samples[channel] = src_sample;
		} 
 
		void copyOut(SampleT& dst_sample, const size_t channel) const noexcept
		{ 
			dst_sample = samples[channel];
		} 
 
		inline SampleT& sample(const size_t channel) noexcept
		{ 
			return samples[channel];
		} 
 
		inline const SampleT& sample(const size_t channel) const noexcept
		{ 
			return samples[channel];
		} 
	}; 


	// Block 
	template<typename SampleT>
	struct Block
	{
		std::vector<SampleT> samples;
		const size_t channels_per_frame;
		const size_t block_size;

//		Block(const Block&) = default;

		explicit Block(const size_t channels_per_frame, const size_t block_size)
			: samples(channels_per_frame * block_size)
			, channels_per_frame(channels_per_frame)
			, block_size(block_size)
		{}

		explicit Block(const Config& cfg)
			: Block(cfg.channels_per_frame, cfg.block_size)
		{
			checkType<SampleT>(cfg.sample_type);
		} 
 
		void copyIn(const Frame<SampleT>& src_frame, const size_t frame) noexcept
		{ 
			std::memcpy( 
				samples.data() + channels_per_frame * frame,
				src_frame.samples.data(),
				sizeof(SampleT) * channels_per_frame
			);
		}
 
		void copyOut(Frame<SampleT>& dst_frame, const size_t frame) const noexcept
		{
			std::memcpy(
				dst_frame.samples.data(),
				samples.data() + channels_per_frame * frame,
				sizeof(SampleT) * channels_per_frame
			);
		}
 
		inline SampleT& sample(const size_t frame, const size_t channel) noexcept
		{
			return samples[channels_per_frame * frame + channel];
		}

		inline const SampleT& sample(const size_t frame, const size_t channel) const noexcept
		{
			return samples[channels_per_frame * frame + channel];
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

//		Buffer(const Buffer&) = default;

		explicit Buffer(const Config& cfg)
			: Buffer(cfg.channels_per_frame, cfg.block_size, cfg.buffer_size)
		{
			checkType<SampleT>(cfg.sample_type);
		} 
 
		void copyIn(const Block<SampleT>& src_block, const size_t block) noexcept
		{ 
			std::memcpy( 
				samples.data() + channels_per_frame * block_size * block,
				src_block.samples.data(),
				sizeof(SampleT) * channels_per_frame * block_size
			); 
		} 
 
		void copyOut(Block<SampleT>& dst_block, const size_t block) const noexcept
		{ 
			std::memcpy( 
				dst_block.samples.data(),
				samples.data() + channels_per_frame * block_size * block,
				sizeof(SampleT) * channels_per_frame * block_size
			); 
		} 
		 
		inline SampleT& sample(const size_t block, const size_t frame, const size_t channel) noexcept
		{ 
			return samples[block_size * block + channels_per_frame * frame + channel];
		} 

		inline const SampleT& sample(const size_t block, const size_t frame, const size_t channel) const noexcept
		{
			return samples[block_size * block + channels_per_frame * frame + channel];
		}
	};
}
