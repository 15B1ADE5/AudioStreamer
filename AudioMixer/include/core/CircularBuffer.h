#pragma once

/**
 * @file CircularBuffer.h
 * @brief Blocking circular buffer and its producer/consumer endpoints.
 *
 * Provides a bounded queue of audio blocks. A producer waits when the buffer is full and a
 * consumer waits when it is empty. The current implementation is intended for one producer
 * and one consumer per CircularBuffer instance.
 */

#include <core/Audio.h>

#include <condition_variable>
#include <memory>
#include <mutex>

namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// CircularBuffer
	/**
	 * @brief A bounded blocking queue of audio blocks.
	 * @tparam SampleT Sample type stored in each block.
	 *
	 * write() blocks while the queue is full; read() blocks while it is empty. This implementation
	 * assumes exactly one producer and one consumer. The last_block flag is carried with the most
	 * recently written block and is reported when the queue drains that terminal block.
	 */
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
		/**
		 * @brief Allocate queue storage and synchronization primitives using cfg.
		 * @param cfg Stream configuration; buffer_size must be non-zero.
		 */
		explicit CircularBuffer(const Config& cfg);

		/**
		 * @brief Enqueue a block, waiting for space if necessary.
		 * @param block Block to enqueue; its dimensions must match the queue configuration.
		 * @param last_block Marks this block as terminal. No further blocks should be written after it.
		 */
		void write(const Block<SampleT>& block, bool last_block = false) noexcept;
		/**
		 * @brief Dequeue a block, waiting for data if necessary.
		 * @param block Receives the dequeued block; its dimensions must match the queue configuration.
		 * @param last_block Set to true when the terminal block is consumed.
		 */
		void read(Block<SampleT>& block, bool& last_block) noexcept;
	};

	// ToDo: Add abstraction "Pipe"
	//-------------------------------------------------------------------------------------------------
	// CircularBufferIn
	/** @brief Producer-facing endpoint for a CircularBuffer. */
	template<typename SampleT>
	class CircularBufferIn
	{
		std::shared_ptr<CircularBuffer<SampleT>> buffer_;

	public:
		/**
		 * @brief Bind this endpoint to a shared buffer.
		 * @param buffer Buffer shared with the consumer endpoint.
		 */
		explicit CircularBufferIn(std::shared_ptr<CircularBuffer<SampleT>> buffer);

		/** @brief Forward a block to the underlying queue. */
		void write(const Block<SampleT>& block, bool last_block = false) noexcept;
	};

	//-------------------------------------------------------------------------------------------------
	// CircularBufferOut
	/** @brief Consumer-facing endpoint for a CircularBuffer. */
	template<typename SampleT>
	class CircularBufferOut
	{
		std::shared_ptr<CircularBuffer<SampleT>> buffer_;

	public:
		/**
		 * @brief Bind this endpoint to a shared buffer.
		 * @param buffer Buffer shared with the producer endpoint.
		 */
		explicit CircularBufferOut(std::shared_ptr<CircularBuffer<SampleT>> buffer);

		/** @brief Forward a read request to the underlying queue. */
		void read(Block<SampleT>& block, bool& last_block) noexcept;
	};

	//-------------------------------------------------------------------------------------------------
	DECLARE_SUPPORTED_AUDIO_TEMPLATES(CircularBuffer);
	DECLARE_SUPPORTED_AUDIO_TEMPLATES(CircularBufferIn);
	DECLARE_SUPPORTED_AUDIO_TEMPLATES(CircularBufferOut);
}
