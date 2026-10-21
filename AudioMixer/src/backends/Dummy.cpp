#include<backends/Dummy.h>

#include <sys/types.h>
#include <unistd.h>


using namespace audio;


//-------------------------------------------------------------------------------------------------
// DummySource
template<typename SampleT>
DummySource<SampleT>::DummySource(
	const std::string& unit_name,
	const Config& cfg,
	std::unique_ptr<CircularBufferIn<SampleT>> output,
	const SampleT sample,
	const std::uint32_t block_processing_delay_us
)
	: Source<SampleT>(unit_name, cfg, std::move(output) )
	, sample_(sample)
	, delay_(static_cast<useconds_t>(block_processing_delay_us) )
{}

template<typename SampleT>
void DummySource<SampleT>::sourceProcedure() noexcept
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

//-------------------------------------------------------------------------------------------------
// DummySink
template<typename SampleT>
DummySink<SampleT>::DummySink(
	const std::string& unit_name,
	const Config& cfg,
	std::unique_ptr<CircularBufferOut<SampleT>> input
)
	: Sink<SampleT>(unit_name, cfg, std::move(input) )
{}

template<typename SampleT>
void DummySink<SampleT>::sinkProcedure() noexcept
{
	// printf("Block: %lu\n", block++);
	for(size_t frame = 0; frame < Sink<SampleT>::block_buffer_.block_size; ++frame)
	{
		// printf("\nFrame %lu: ", frame);
		for(size_t ch = 0; ch < Sink<SampleT>::block_buffer_.channels_per_frame; ++ch)
		{
			// printf("0x%08X : ", Sink<SampleT>::block_buffer_.sample(frame, ch) );
		}
	}
	// printf("\n------------------------------------\n");
}

//-------------------------------------------------------------------------------------------------
INSTANTIATE_SUPPORTED_AUDIO_TEMPLATES(audio::DummySource);
INSTANTIATE_SUPPORTED_AUDIO_TEMPLATES(audio::DummySink);
