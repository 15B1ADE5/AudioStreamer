#include <core/CircularBuffer.h>

#include <utility>

using namespace audio;

//-------------------------------------------------------------------------------------------------
// CircularBuffer
template<typename SampleT>
CircularBuffer<SampleT>::CircularBuffer(const Config& cfg)
	: Buffer<SampleT>(cfg)
{}

template<typename SampleT>
void CircularBuffer<SampleT>::write(const Block<SampleT>& block, bool last_block) noexcept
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

template<typename SampleT>
void CircularBuffer<SampleT>::read(Block<SampleT>& block, bool& last_block) noexcept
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
	if (!(--blocks_to_read_) && last_block_written_)
	{
		last_block = true;
		last_block_written_ = false;
	}
	buffer_not_empty_.notify_one();
}

//-------------------------------------------------------------------------------------------------
// CircularBufferIn
template<typename SampleT>
CircularBufferIn<SampleT>::CircularBufferIn(std::shared_ptr<CircularBuffer<SampleT>> buffer)
	: buffer_(std::move(buffer))
{}

template<typename SampleT>
void CircularBufferIn<SampleT>::write(const Block<SampleT>& block, bool last_block) noexcept
{
	buffer_->write(block, last_block);
}

//-------------------------------------------------------------------------------------------------
// CircularBufferOut
template<typename SampleT>
CircularBufferOut<SampleT>::CircularBufferOut(std::shared_ptr<CircularBuffer<SampleT>> buffer)
	: buffer_(std::move(buffer))
{}

template<typename SampleT>
void CircularBufferOut<SampleT>::read(Block<SampleT>& block, bool& last_block) noexcept
{
	buffer_->read(block, last_block);
}

//-------------------------------------------------------------------------------------------------
INSTANTIATE_SUPPORTED_AUDIO_TEMPLATES(audio::CircularBuffer);
INSTANTIATE_SUPPORTED_AUDIO_TEMPLATES(audio::CircularBufferIn);
INSTANTIATE_SUPPORTED_AUDIO_TEMPLATES(audio::CircularBufferOut);
