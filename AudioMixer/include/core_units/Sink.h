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
			std::unique_ptr<CircularBufferOut<SampleT>> input);

	protected:
		virtual void sinkProcedure() noexcept = 0;
		void procedure() noexcept override;
	};

	DECLARE_SUPPORTED_AUDIO_TEMPLATES(Sink);
}
