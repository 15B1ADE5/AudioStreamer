#pragma once

#include <core_units/Source.h>
#include <core_units/Sink.h>

#include <unistd.h>

namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// DummySource
	template<typename SampleT>
	class DummySource : public Source<SampleT>
	{
		SampleT sample = 0;

	public:
		explicit DummySource(
			const std::string& unit_name,
			const Config& cfg,
			std::unique_ptr<CircularBufferIn<SampleT>> output
		)
			: Source<SampleT>(unit_name, cfg, std::move(output) )
		{}

	protected:
		void sourceProcedure() noexcept override
		{
			for(size_t frame = 0; frame < Source<SampleT>::block_buffer_.block_size; ++frame)
			{
				for(size_t ch = 0; ch < Source<SampleT>::block_buffer_.channels_per_frame; ++ch)
				{
					Source<SampleT>::block_buffer_.sample(frame, ch) = 0;//sample + ch;
				}
				sample += 0x1000;
			}
			usleep(1'000'000);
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
