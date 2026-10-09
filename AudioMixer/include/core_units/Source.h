#pragma once

#include <core/Audio.h>
#include <core/CircularBuffer.h>
#include <core/Unit.h>
#include <memory>
#include <string>

namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// Source
	template<typename SampleT>
	class Source : public Unit
	{
	protected:
		Block<SampleT> block_buffer_;

	private:
		std::unique_ptr<CircularBufferIn<SampleT>> out_;
		std::atomic<bool> request_stop_;

	public:
		explicit Source(
			const std::string& unit_name,
			const Config& cfg,
			std::unique_ptr<CircularBufferIn<SampleT>> output
		)
			: Unit(unit_name)
			, block_buffer_(cfg)
			, out_(std::move(output) )
		{}
	
		void stopSource() // ToDo: consider overriding Unit::stop() with this
		{
			request_stop_ = true;
		}

	protected:
		virtual void sourceProcedure() noexcept =0;

		void procedure() noexcept override
		{
			sourceProcedure();

			bool last_block = request_stop_;

			out_->write(block_buffer_, last_block);
			
			if(last_block)
			{
				this->stop();
				request_stop_ = false;
			}
		}
		
	};

}
