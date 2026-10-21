#include <core_units/Source.h>

#include <utility>

using namespace audio;


template<typename SampleT>
Source<SampleT>::Source(
	const std::string& unit_name,
	const Config& cfg,
	std::unique_ptr<CircularBufferIn<SampleT>> output
)
	: Unit(unit_name)
	, block_buffer_(cfg)
	, out_(std::move(output))
{}

template<typename SampleT>
void Source<SampleT>::stopSource()
{
	request_stop_ = true;
}

template<typename SampleT>
void Source<SampleT>::procedure() noexcept
{
	sourceProcedure();

	bool last_block = request_stop_;
	out_->write(block_buffer_, last_block);

	if (last_block)
	{
		this->stop();
		request_stop_ = false;
	}
}


//-------------------------------------------------------------------------------------------------
INSTANTIATE_SUPPORTED_AUDIO_TEMPLATES(audio::Source);
