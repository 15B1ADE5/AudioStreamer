#pragma once

#include <core/Audio.h>

#include <condition_variable>
#include <memory>
#include <mutex>

namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// CircularBuffer
	template<typename SampleT>
	class CircularBuffer : private Buffer<SampleT>
	{
		std::size_t write_pos_ = 0;
		std::size_t read_pos_ = 0;
		std::size_t blocks_to_read_ = 0;
		bool last_block_written_ = false;

		std::mutex mutex_;
		std::condition_variable buffer_not_empty_;
		std::condition_variable buffer_not_full_;

	public:
		explicit CircularBuffer(const Config& cfg);

		void write(const Block<SampleT>& block, bool last_block = false) noexcept;
		void read(Block<SampleT>& block, bool& last_block) noexcept;
	};

	// ToDo: Add abstraction "Pipe"
	//-------------------------------------------------------------------------------------------------
	// CircularBufferIn
	template<typename SampleT>
	class CircularBufferIn
	{
		std::shared_ptr<CircularBuffer<SampleT>> buffer_;

	public:
		explicit CircularBufferIn(std::shared_ptr<CircularBuffer<SampleT>> buffer);

		void write(const Block<SampleT>& block, bool last_block = false) noexcept;
	};

	//-------------------------------------------------------------------------------------------------
	// CircularBufferOut
	template<typename SampleT>
	class CircularBufferOut
	{
		std::shared_ptr<CircularBuffer<SampleT>> buffer_;

	public:
		explicit CircularBufferOut(std::shared_ptr<CircularBuffer<SampleT>> buffer);

		void read(Block<SampleT>& block, bool& last_block) noexcept;
	};

	//-------------------------------------------------------------------------------------------------
	DECLARE_SUPPORTED_AUDIO_TEMPLATES(CircularBuffer);
	DECLARE_SUPPORTED_AUDIO_TEMPLATES(CircularBufferIn);
	DECLARE_SUPPORTED_AUDIO_TEMPLATES(CircularBufferOut);
}
