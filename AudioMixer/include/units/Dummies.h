#pragma once

#include <core/Audio.h>
#include <core/CircularBuffer.h>
#include <core/Unit.h>
#include <cstddef>
#include <memory>


namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// DummyDSP
	template<typename SampleT>
	class DummyDSP : public Unit
	{
		std::unique_ptr<CircularBufferOut<SampleT>> in_;
		std::unique_ptr<CircularBufferIn<SampleT>> out_;
		
		Block<SampleT> block_buffer_;

	public:
		explicit DummyDSP(
			const Config& cfg,
			std::unique_ptr<CircularBufferOut<SampleT>> input,
			std::unique_ptr<CircularBufferIn<SampleT>> output
		)
			: in_(std::move(input) )
			, out_(std::move(output) )
			, block_buffer_(cfg)
			, Unit("DummyDSP")
		{}

	protected:
		void procedure() override
		{
			in_->read(block_buffer_);
			out_->write(block_buffer_);
		}

	};


	//-------------------------------------------------------------------------------------------------
	// DummySource
	template<typename SampleT>
	class DummySource : public Unit
	{
		std::unique_ptr<CircularBufferIn<SampleT>> out_;
		
		Block<SampleT> block_buffer_;

	public:
		explicit DummySource(
			const Config& cfg,
			std::unique_ptr<CircularBufferIn<SampleT>> output
		)
			: out_(std::move(output) )
			, block_buffer_(cfg)
			, Unit("DummySource")
		{}

	protected:
		void procedure() override
		{
			SampleT sample = 0;
			for(size_t frame = 0; frame < block_buffer_.block_size; ++frame)
			{
				for(size_t ch = 0; ch < block_buffer_.channels_per_frame; ++ch)
				{
					block_buffer_.sample(frame, ch) = sample;
					sample++;
				}
			}
			out_->write(block_buffer_);
		}


	};

#include <stdio.h>
	//-------------------------------------------------------------------------------------------------
	// DummySink
	template<typename SampleT>
	class DummySink : public Unit
	{
		std::unique_ptr<CircularBufferOut<SampleT>> in_;
		
		Block<SampleT> block_buffer_;

	public:
		explicit DummySink(
			const Config& cfg,
			std::unique_ptr<CircularBufferOut<SampleT>> input
		)
			: in_(std::move(input) )
			, block_buffer_(cfg)
			, Unit("DummySink")
		{}

	protected:
		void procedure() override
		{
			in_->read(block_buffer_);

			for(size_t frame = 0; frame < block_buffer_.block_size; ++frame)
			{
				printf("\nFrame %d: ", frame);
				for(size_t ch = 0; ch < block_buffer_.channels_per_frame; ++ch)
				{
					printf("0x%08X : ", block_buffer_.sample(frame, ch) );
				}
			}

			printf("\n------------------------------------\n");
		}

	};


}
