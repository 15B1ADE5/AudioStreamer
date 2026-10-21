#include <core_units/DSP.h>

#include <utility>

using namespace audio;


template<typename SampleT>
DSP<SampleT>::DSP(
	const std::string& unit_name,
	const Config& cfg,
	std::vector<std::unique_ptr<CircularBufferOut<SampleT>>>& inputs,
	std::vector<std::unique_ptr<CircularBufferIn<SampleT>>>& outputs
)
	: Unit(unit_name)
	, inputs_(std::move(inputs))
	, outputs_(std::move(outputs))
{
	// ToDo: move to init list one-liner, do move/vopy constructors for basic structs
	input_buffers_.reserve(inputs_.size());
	last_block_captured_from_input.reserve(inputs_.size());
	for (const auto& _ : inputs_)
	{
		input_buffers_.emplace_back(cfg);
		last_block_captured_from_input.emplace_back(false);
	}

	output_buffers_.reserve(outputs_.size());
	for (const auto& _ : outputs_)
	{
		output_buffers_.emplace_back(cfg);
	}
}

template<typename SampleT>
void DSP<SampleT>::procedure() noexcept
{
	bool stop_procedure_requested = false;
	bool all_inputs_stopped = true;

	for (std::size_t i = 0; i < inputs_.size(); ++i)
	{
		if (!last_block_captured_from_input[i])
		{
			bool last_block_captured_t = false;
			inputs_[i]->read(input_buffers_[i], last_block_captured_t);

			last_block_captured_from_input[i] = last_block_captured_t;
			stop_procedure_requested |= last_block_captured_t;
			all_inputs_stopped &= last_block_captured_t;
		}
	}

	if (!stop_procedure_started)
	{
		DSPProcedure();

		for (std::size_t i = 0; i < outputs_.size(); ++i)
		{
			outputs_[i]->write(output_buffers_[i], stop_procedure_requested);
		}
	}

	stop_procedure_started |= stop_procedure_requested;

	if (all_inputs_stopped)
	{
		for (std::size_t i = 0; i < inputs_.size(); ++i)
		{
			last_block_captured_from_input[i] = false;
		}
		stop_procedure_started = false;
		this->stop();
	}
}


//-------------------------------------------------------------------------------------------------
INSTANTIATE_SUPPORTED_AUDIO_TEMPLATES(audio::DSP);
