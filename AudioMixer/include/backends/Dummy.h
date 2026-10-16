#pragma once

#include <core_units/Source.h>
#include <core_units/Sink.h>

#include <sys/types.h>
#include <unistd.h>

namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// DummySource
	template<typename SampleT>
	class DummySource : public Source<SampleT>
	{
		const SampleT sample_ = 0;
		const useconds_t delay_;

	public:
		explicit DummySource(
			const std::string& unit_name,
			const Config& cfg,
			std::unique_ptr<CircularBufferIn<SampleT>> output,
			const SampleT sample = 0x0,
			const std::uint32_t block_processing_delay_us = 0
		)
			: Source<SampleT>(unit_name, cfg, std::move(output) )
			, sample_(sample)
			, delay_(static_cast<useconds_t>(block_processing_delay_us) )
		{}

	protected:
		void sourceProcedure() noexcept override
		{
			for(size_t frame = 0; frame < Source<SampleT>::block_buffer_.block_size; ++frame)
			{
				for(size_t ch = 0; ch < Source<SampleT>::block_buffer_.channels_per_frame; ++ch)
				{
					Source<SampleT>::block_buffer_.sample(frame, ch) = sample_;
				}
			}
			if(delay_)
			{
				usleep(delay_);
			}
		}

	};

#include <stdio.h>
	//-------------------------------------------------------------------------------------------------
	// DummySink
	template<typename SampleT>
	class DummySink : public Sink<SampleT>
	{
		size_t block = 0;
	public:
		explicit DummySink(
			const std::string& unit_name,
			const Config& cfg,
			std::unique_ptr<CircularBufferOut<SampleT>> input
		)
			: Sink<SampleT>(unit_name, cfg, std::move(input) )
		{}

	protected:
		void sinkProcedure() noexcept override
		{
			printf("Block: %lu\n", block++);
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
