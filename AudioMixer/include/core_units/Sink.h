#pragma once

#include <core/Audio.h>
#include <core/CircularBuffer.h>
#include <core/Unit.h>
#include <memory>
#include <string>

namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// Sink
	template<typename SampleT>
	class Sink : public Unit
	{
	protected:
		Block<SampleT> block_buffer_;

	private:
		std::unique_ptr<CircularBufferOut<SampleT>> in_;

	public:
		explicit Sink(
			const std::string& unit_name,
			const Config& cfg,
			std::unique_ptr<CircularBufferOut<SampleT>> input
		)
			: Unit(unit_name)
			, block_buffer_(cfg)
			, in_(std::move(input) )
		{}

	protected:
		virtual void sinkProcedure() noexcept =0;

		void procedure() noexcept override
		{
			bool last_block_captured = false;
			in_->read(block_buffer_, last_block_captured);

			sinkProcedure();

			if(last_block_captured) this->stop();
		}

	};

}

