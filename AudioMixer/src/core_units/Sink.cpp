#include <core_units/Sink.h>

#include <utility>

using namespace audio;


template<typename SampleT>
Sink<SampleT>::Sink(
	const std::string& unit_name,
	const Config& cfg,
	std::unique_ptr<CircularBufferOut<SampleT>> input
)
	: Unit(unit_name)
	, block_buffer_(cfg)
	, in_(std::move(input))
{}

template<typename SampleT>
void Sink<SampleT>::procedure() noexcept
{
	bool last_block_captured = false;
	in_->read(block_buffer_, last_block_captured);

	sinkProcedure();

	if (last_block_captured)
	{
		this->stop();
	}
}


//-------------------------------------------------------------------------------------------------
INSTANTIATE_SUPPORTED_AUDIO_TEMPLATES(audio::Sink);
