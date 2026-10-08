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
		Block<SampleT> block_buffer_;
		std::unique_ptr<CircularBufferOut<SampleT>> in_;
		std::unique_ptr<CircularBufferIn<SampleT>> out_;
		
	public:
		explicit DummyDSP(
			const Config& cfg,
			std::unique_ptr<CircularBufferOut<SampleT>> input,
			std::unique_ptr<CircularBufferIn<SampleT>> output
		)
			: Unit("DummyDSP")
			, block_buffer_(cfg)
			, in_(std::move(input) )
			, out_(std::move(output) )
		{}

	protected:
		void procedure() override
		{
			bool last_block_captured = false;
			
			in_->read(block_buffer_, last_block_captured);
			out_->write(block_buffer_, last_block_captured);

			if(last_block_captured) this->stop();
		}

	};


	//-------------------------------------------------------------------------------------------------
	// DummySource
	template<typename SampleT>
	class DummySource : public Unit
	{
		Block<SampleT> block_buffer_;
		std::unique_ptr<CircularBufferIn<SampleT>> out_;
		
		std::atomic<bool> request_stop_;

	public:
		explicit DummySource(
			const Config& cfg,
			std::unique_ptr<CircularBufferIn<SampleT>> output
		)
			: Unit("DummySource")
			, block_buffer_(cfg)
			, out_(std::move(output) )
		{}
	
		void stopSource()
		{
			request_stop_ = true;
		}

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
			
			bool last_block = request_stop_;

			out_->write(block_buffer_, last_block);
			
			if(last_block)
			{
				this->stop();
				request_stop_ = false;
			}
		}

	};

#include <stdio.h>
	//-------------------------------------------------------------------------------------------------
	// DummySink
	template<typename SampleT>
	class DummySink : public Unit
	{
		Block<SampleT> block_buffer_;
		std::unique_ptr<CircularBufferOut<SampleT>> in_;
		
	public:
		explicit DummySink(
			const Config& cfg,
			std::unique_ptr<CircularBufferOut<SampleT>> input
		)
			: Unit("DummySink")
			, block_buffer_(cfg)
			, in_(std::move(input) )
		{}

	protected:
		void procedure() override
		{
			bool last_block_captured = false;

			in_->read(block_buffer_, last_block_captured);

			for(size_t frame = 0; frame < block_buffer_.block_size; ++frame)
			{
				printf("\nFrame %lu: ", frame);
				for(size_t ch = 0; ch < block_buffer_.channels_per_frame; ++ch)
				{
					printf("0x%08X : ", block_buffer_.sample(frame, ch) );
				}
			}

			printf("\n------------------------------------\n");

			if(last_block_captured) this->stop();
		}

	};


}
