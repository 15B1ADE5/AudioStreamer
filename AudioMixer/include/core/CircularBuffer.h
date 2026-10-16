#pragma once

#include <core/Audio.h>

#include <memory>
#include <mutex>
#include <condition_variable>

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
		explicit CircularBuffer(const Config& cfg)
			: Buffer<SampleT>(cfg)
		{}

		void write(const Block<SampleT>& block, bool last_block = false) noexcept
		{
			std::unique_lock lock(mutex_);
			buffer_not_empty_.wait(
				lock,
				[this]{ return (blocks_to_read_ < this->buffer_size); }
			);	
			lock.unlock();

			this->copyIn(block, write_pos_);

			lock.lock();
			write_pos_ = (write_pos_ + 1) % this->buffer_size;
			++blocks_to_read_;
			last_block_written_ = last_block;
			buffer_not_full_.notify_one();
		}

		void read(Block<SampleT>& block, bool& last_block) noexcept
		{
			std::unique_lock lock(mutex_);
			buffer_not_full_.wait(
				lock,
				[this]{ return blocks_to_read_ > 0; }
			);	
			lock.unlock();

			this->copyOut(block, read_pos_);

			lock.lock();
			read_pos_ = (read_pos_ + 1) % this->buffer_size;
			if( !(--blocks_to_read_) && last_block_written_)
			{
				last_block = true;
				last_block_written_ = false;
			}
			buffer_not_empty_.notify_one();
		}
	};
	
	// ToDo: Add abstraction "Pipe"
	//-------------------------------------------------------------------------------------------------
	// CircularBufferIn
	template<typename SampleT>
	class CircularBufferIn
	{
		std::shared_ptr<CircularBuffer<SampleT>> buffer_;

	public:
		explicit CircularBufferIn(std::shared_ptr<CircularBuffer<SampleT>> buffer)
			: buffer_(buffer)
		{}

		void write(const Block<SampleT>& block, bool last_block = false) noexcept
		{
			buffer_->write(block, last_block);
		}
	};

	//-------------------------------------------------------------------------------------------------
	// CircularBufferOut
	template<typename SampleT>
	class CircularBufferOut
	{
		std::shared_ptr<CircularBuffer<SampleT>> buffer_;

	public:
		explicit CircularBufferOut(std::shared_ptr<CircularBuffer<SampleT>> buffer)
			: buffer_(buffer)
		{}

		void read(Block<SampleT>& block, bool& last_block) noexcept
		{
			buffer_->read(block, last_block);
		}
	};
}
