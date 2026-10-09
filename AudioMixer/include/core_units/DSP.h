#pragma once

#include <core/Audio.h>
#include <core/CircularBuffer.h>
#include <core/Unit.h>
#include <memory>
#include <string>

namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// DSP
	template<typename SampleT>
	class DSP : public Unit
	{
	protected:
		std::vector<Block<SampleT>> input_buffers_;
		std::vector<Block<SampleT>> output_buffers_;

	private:
		std::vector<std::unique_ptr<CircularBufferOut<SampleT>>> inputs_;
		std::vector<std::unique_ptr<CircularBufferIn<SampleT>>> outputs_;

		std::vector<bool> last_block_captured_from_input;
		bool stop_procedure_started = false;

	public:
		explicit DSP(
			const std::string& unit_name,
			const Config& cfg,
			std::vector<std::unique_ptr<CircularBufferOut<SampleT>>>& inputs,
			std::vector<std::unique_ptr<CircularBufferIn<SampleT>>>& outputs
		)
			: Unit(unit_name)
			, inputs_(std::move(inputs) )
			, outputs_(std::move(outputs) )
		{
			// ToDo: move to init list one-liner, do move/vopy constructors for basic structs
			input_buffers_.reserve(inputs_.size() );
			last_block_captured_from_input.reserve(inputs_.size() );
			for(const auto& _ : inputs_)
			{
				input_buffers_.emplace_back(cfg);
				last_block_captured_from_input.emplace_back(false);
			}

			output_buffers_.reserve(outputs_.size() );
			for(const auto& _ : outputs_)
			{
				output_buffers_.emplace_back(cfg);
			}
		}

	protected:
		virtual void DSPProcedure() noexcept =0;

		void procedure() noexcept override
		{
			bool stop_procedure_requested = false;
			bool all_inputs_stopped = true;

			for(size_t i = 0; i < inputs_.size(); ++i)
			{
				if(!last_block_captured_from_input[i])
				{
					bool last_block_captured_t = false;
					inputs_[i]->read(input_buffers_[i], last_block_captured_t);
				
					last_block_captured_from_input[i] = last_block_captured_t;
					stop_procedure_requested |= last_block_captured_t;
					all_inputs_stopped &= last_block_captured_t;
				}
			}

			if(!stop_procedure_started)
			{
				DSPProcedure();

				for(size_t i = 0; i < outputs_.size(); ++i)
				{
					outputs_[i]->write(output_buffers_[i], stop_procedure_requested);
				}
			}

			stop_procedure_started |= stop_procedure_requested;

			if(all_inputs_stopped)
			{
				for(size_t i = 0; i < inputs_.size(); ++i)
				{
					last_block_captured_from_input[i] = false;
				}
				stop_procedure_started = false;
				this->stop();
			}
		}
	};

}
