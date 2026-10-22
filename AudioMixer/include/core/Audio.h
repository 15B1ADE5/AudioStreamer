#pragma once

/**
 * @file Audio.h
 * @brief Fundamental audio sample types, configuration, and sample containers.
 *
 * Defines the supported signed sample types, sample-format helpers, stream configuration,
 * and the Frame, Block, and Buffer storage types used by the mixer. Audio samples are stored
 * contiguously, with channels laid out consecutively within each frame.
 */

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>
#include <cstring>
#include <exception>
#include <type_traits>

#include <stdio.h>

/** @namespace audio
 * @brief Core audio types, processing units, and backend adapters.
 */
namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// Basic Definitions
	/** @brief Signed 8-bit PCM sample type. */
	typedef std::int8_t s8;
	/** @brief Signed 16-bit PCM sample type. */
	typedef std::int16_t s16;
	/** @brief Signed 32-bit PCM sample type. */
	typedef std::int32_t s32;

/** @brief Declare extern-template instantiations for the supported signed audio sample types. */
#define DECLARE_SUPPORTED_AUDIO_TEMPLATES(Class) \
	extern template class Class<audio::s8>; \
	extern template class Class<audio::s16>; \
	extern template class Class<audio::s32>;

/** @brief Explicitly instantiate a class template for s8, s16, and s32. */
#define INSTANTIATE_SUPPORTED_AUDIO_TEMPLATES(Class) \
	template class Class<audio::s8>; \
	template class Class<audio::s16>; \
	template class Class<audio::s32>;


	/** @brief Supported signed PCM sample formats; enumerator values are bits per sample. */
	enum class SampleType : std::uint8_t
	{
		S8 = 8,  /**< Signed 8-bit samples. */
		S16 = 16,/**< Signed 16-bit samples. */
		S32 = 32 /**< Signed 32-bit samples. */
	};

	/** @brief Return whether value denotes one of the supported SampleType values. */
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

	/** @brief Return the storage size in bytes for a supported sample type, or zero for an invalid value. */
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

	/** @brief Convert a supported sample storage size in bytes to SampleType. @throws std::runtime_error for unsupported sizes. */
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

	/**
	 * @brief Validate that SampleT matches a configured sample format.
	 * @tparam SampleT Sample storage type; supported values are s8, s16, and s32.
	 * @param type Configured format to compare with SampleT.
	 * @throws std::runtime_error if SampleT is unsupported or does not match type.
	 */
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

	/**
	 * @brief Rescale a sample between supported integer sample widths.
	 * @tparam SampleInT Input sample type.
	 * @tparam SampleOutT Output sample type.
	 * @param in Input sample.
	 * @return A width-rescaled sample. This helper scales by the ratio of sizeof types; it does not
	 *         perform saturation or validate that the types are supported PCM widths.
	 */
	template<typename SampleInT, typename SampleOutT>
	SampleOutT inline rescaleSample(const SampleInT in)
	{
		constexpr int in_bits = std::numeric_limits<SampleInT>::digits;
		constexpr int out_bits = std::numeric_limits<SampleOutT>::digits;

		if constexpr(in_bits == out_bits)
		{
			return static_cast<SampleOutT>(in);
		}
		else if constexpr(in_bits < out_bits)
		{
			return static_cast<SampleOutT>(in) << (out_bits - in_bits);
		}
		else
		{
			return static_cast<SampleOutT>(in >> (in_bits - out_bits));
		}
	}

	/** @name Supported sample rates (samples per second). */
	/// @{ 
	inline constexpr std::uint32_t sample_rate_8kHz = 8'000;
	inline constexpr std::uint32_t sample_rate_16kHz = 16000;
	inline constexpr std::uint32_t sample_rate_44_1kHz = 44100;
	inline constexpr std::uint32_t sample_rate_48kHz = 48000;
	inline constexpr std::uint32_t sample_rate_96kHz = 96000;
	/// @}
	
	//-------------------------------------------------------------------------------------------------
	// Basic Audio Types
	
	/**
	 * @brief Describes the sample format and block/buffer dimensions of an audio stream.
	 *
	 * block_size is measured in frames, channels_per_frame is the number of samples per frame,
	 * and buffer_size is the number of blocks in a buffer. sample_size is measured in bytes.
	 */
	struct Config
	{
		/** @brief Sample rate in frames per second. */
		std::uint32_t sample_rate = sample_rate_48kHz;
		/** @brief Signed sample representation. */
		SampleType sample_type = SampleType::S32;
		/** @brief Size of one sample in bytes. */
		std::size_t sample_size = sizeof(s32);
		/** @brief Number of channels (samples) in each frame. */
		std::size_t channels_per_frame = 1;
		/** @brief Number of frames per block. */
		std::size_t block_size = 256;
		/** @brief Number of blocks held by a buffer. */
		std::size_t buffer_size = 32;

		/** @brief Copy a stream configuration. */
		Config(const Config&) = default;

		/**
		 * @brief Construct a configuration using a sample format enum.
		 * @param sample_rate Frames per second.
		 * @param sample_type Signed sample format.
		 * @param channels_per_frame Samples per frame.
		 * @param block_size Frames per block.
		 * @param buffer_size Blocks in a buffer.
		 */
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

		/**
		 * @brief Construct a configuration using a sample size in bytes.
		 * @param sample_rate Frames per second.
		 * @param sample_size Sample storage size in bytes; supported values are 1, 2, and 4.
		 * @param channels_per_frame Samples per frame.
		 * @param block_size Frames per block.
		 * @param buffer_size Blocks in a buffer.
		 */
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

	/**
	 * @brief A single interleaved frame containing one sample per channel.
	 * @tparam SampleT Integer sample storage type.
	 */
	template<typename SampleT>
	struct Frame
	{
		/** @brief Channel samples in interleaved frame order. */
		std::vector<SampleT> samples;
		/** @brief Number of samples/channels in this frame. */
		// Kept mutable because current TSCodec code reassigns frames with different channel counts.
		size_t channels_per_frame;

//		Frame(const Frame&) = default;

		/** @brief Create a frame with the specified number of channels. */
		explicit Frame(const size_t channels_per_frame)
			: samples(channels_per_frame)
			, channels_per_frame(channels_per_frame)
		{
		}

		/** @brief Create a frame from a configuration and validate SampleT. */
		explicit Frame(const Config& cfg)
			: Frame(cfg.channels_per_frame)
		{
			checkType<SampleT>(cfg.sample_type);
		} 
 
		/** @brief Copy one sample into the given channel; channel must be in range. */
		void copyIn(const SampleT& src_sample, const size_t channel) noexcept
		{ 
			samples[channel] = src_sample;
		} 
 
		/** @brief Copy the sample at channel into dst_sample; channel must be in range. */
		void copyOut(SampleT& dst_sample, const size_t channel) const noexcept
		{ 
			dst_sample = samples[channel];
		} 
 
		/** @brief Access a mutable channel sample; channel must be in range. */
		inline SampleT& sample(const size_t channel) noexcept
		{ 
			return samples[channel];
		} 
 
		/** @brief Access a channel sample without modifying it; channel must be in range. */
		inline const SampleT& sample(const size_t channel) const noexcept
		{ 
			return samples[channel];
		} 
	}; 


	/**
	 * @brief A contiguous sequence of audio frames.
	 * @tparam SampleT Integer sample storage type.
	 */
	template<typename SampleT>
	struct Block
	{
		/** @brief Samples stored frame-major, with channels consecutive inside each frame. */
		std::vector<SampleT> samples;
		/** @brief Number of channels in each frame. */
		const size_t channels_per_frame;
		/** @brief Number of frames stored in this block. */
		const size_t block_size;

//		Block(const Block&) = default;

		/** @brief Allocate a block with the given channel count and frame count. */
		explicit Block(const size_t channels_per_frame, const size_t block_size)
			: samples(channels_per_frame * block_size)
			, channels_per_frame(channels_per_frame)
			, block_size(block_size)
		{}

		/** @brief Allocate a block from a configuration and validate SampleT. */
		explicit Block(const Config& cfg)
			: Block(cfg.channels_per_frame, cfg.block_size)
		{
			checkType<SampleT>(cfg.sample_type);
		} 
 
		/** @brief Copy src_frame into the selected frame slot; dimensions must match. */
		void copyIn(const Frame<SampleT>& src_frame, const size_t frame) noexcept
		{ 
			std::memcpy( 
				samples.data() + channels_per_frame * frame,
				src_frame.samples.data(),
				sizeof(SampleT) * channels_per_frame
			);
		}
 
		/** @brief Copy the selected frame slot into dst_frame; dimensions must match. */
		void copyOut(Frame<SampleT>& dst_frame, const size_t frame) const noexcept
		{
			std::memcpy(
				dst_frame.samples.data(),
				samples.data() + channels_per_frame * frame,
				sizeof(SampleT) * channels_per_frame
			);
		}
 
		/** @brief Access a mutable sample at (frame, channel); indices must be in range. */
		inline SampleT& sample(const size_t frame, const size_t channel) noexcept
		{
			return samples[channels_per_frame * frame + channel];
		}

		/** @brief Access a sample at (frame, channel) without modifying it. */
		inline const SampleT& sample(const size_t frame, const size_t channel) const noexcept
		{
			return samples[channels_per_frame * frame + channel];
		}
	};
	
	/**
	 * @brief Storage for a fixed number of audio blocks.
	 * @tparam SampleT Integer sample storage type.
	 */
	template<typename SampleT>
	struct Buffer
	{
		/** @brief Contiguous samples for all blocks in frame-major/channel-major order. */
		std::vector<SampleT> samples;
		/** @brief Number of channels per frame. */
		const size_t channels_per_frame;
		/** @brief Number of frames per block. */
		const size_t block_size;
		/** @brief Number of blocks reserved in the buffer. */
		const size_t buffer_size;
		
		/** @brief Allocate storage for buffer_size blocks of block_size frames. */
		explicit Buffer(const size_t channels_per_frame, const size_t block_size, const size_t buffer_size)
			: samples(channels_per_frame * block_size * buffer_size)
			, channels_per_frame(channels_per_frame)
			, block_size(block_size)
			, buffer_size(buffer_size)
		{}

//		Buffer(const Buffer&) = default;

		/** @brief Allocate storage from a configuration and validate SampleT. */
		explicit Buffer(const Config& cfg)
			: Buffer(cfg.channels_per_frame, cfg.block_size, cfg.buffer_size)
		{
			checkType<SampleT>(cfg.sample_type);
		} 
 
		/** @brief Copy src_block into the selected storage slot; dimensions must match. */
		void copyIn(const Block<SampleT>& src_block, const size_t block) noexcept
		{ 
			std::memcpy( 
				samples.data() + channels_per_frame * block_size * block,
				src_block.samples.data(),
				sizeof(SampleT) * channels_per_frame * block_size
			); 
		} 
 
		/** @brief Copy the selected storage slot into dst_block; dimensions must match. */
		void copyOut(Block<SampleT>& dst_block, const size_t block) const noexcept
		{ 
			std::memcpy( 
				dst_block.samples.data(),
				samples.data() + channels_per_frame * block_size * block,
				sizeof(SampleT) * channels_per_frame * block_size
			); 
		} 
		 
		/** @brief Access a mutable sample by block, frame, and channel indices. */
		inline SampleT& sample(const size_t block, const size_t frame, const size_t channel) noexcept
		{ 
			return samples[block_size * block + channels_per_frame * frame + channel];
		} 

		/** @brief Access a sample by block, frame, and channel indices without modifying it. */
		inline const SampleT& sample(const size_t block, const size_t frame, const size_t channel) const noexcept
		{
			return samples[block_size * block + channels_per_frame * frame + channel];
		}
	};
}
