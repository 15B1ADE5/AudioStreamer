#pragma once

#include <core/Audio.h>
#include <core/CircularBuffer.h>
#include <core/Unit.h>

#include <atomic>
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
			std::unique_ptr<CircularBufferIn<SampleT>> output);

		void stopSource(); // ToDo: consider overriding Unit::stop() with this

	protected:
		virtual void sourceProcedure() noexcept = 0;
		void procedure() noexcept override;
	};

	DECLARE_SUPPORTED_AUDIO_TEMPLATES(Source);
}
