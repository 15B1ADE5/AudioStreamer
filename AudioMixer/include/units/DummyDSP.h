#pragma once

#include <core/Audio.h>
#include <core/CircularBuffer.h>
#include <core/Unit.h>

#include <core_units/DSP.h>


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
}
