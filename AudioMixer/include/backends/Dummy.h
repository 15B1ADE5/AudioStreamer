#pragma once

#include <core/Audio.h>
#include <core/CircularBuffer.h>
#include <core/Unit.h>

#include <units/Source.h>
#include <units/Sink.h>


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
	class DummySource : public Source<SampleT>
	{
	public:
		explicit DummySource(
			const std::string& unit_name,
			const Config& cfg,
			std::unique_ptr<CircularBufferIn<SampleT>> output
		)
			: Source<SampleT>(unit_name, cfg, std::move(output) )
		{}

	protected:
		void sourceProcedure() override
		{
			SampleT sample = 0;
			for(size_t frame = 0; frame < Source<SampleT>::block_buffer_.block_size; ++frame)
			{
				for(size_t ch = 0; ch < Source<SampleT>::block_buffer_.channels_per_frame; ++ch)
				{
					Source<SampleT>::block_buffer_.sample(frame, ch) = sample;
					sample++;
				}
			}
		}

	};

#include <stdio.h>
	//-------------------------------------------------------------------------------------------------
	// DummySink
	template<typename SampleT>
	class DummySink : public Sink<SampleT>
	{
	public:
		explicit DummySink(
			const std::string& unit_name,
			const Config& cfg,
			std::unique_ptr<CircularBufferOut<SampleT>> input
		)
			: Sink<SampleT>(unit_name, cfg, std::move(input) )
		{}

	protected:
		void sinkProcedure() override
		{
			for(size_t frame = 0; frame < Sink<SampleT>::block_buffer_.block_size; ++frame)
			{
				printf("\nFrame %lu: ", frame);
				for(size_t ch = 0; ch < Sink<SampleT>::block_buffer_.channels_per_frame; ++ch)
				{
					printf("0x%08X : ", Sink<SampleT>::block_buffer_.sample(frame, ch) );
				}
			}
			printf("\n------------------------------------\n");
		}

	};


}
