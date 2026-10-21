#pragma once

#include <core_units/Source.h>
#include <core_units/Sink.h>

namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// DummySource
	template<typename SampleT>
	class DummySource : public Source<SampleT>
	{
		const SampleT sample_ = 0;
		const useconds_t delay_;

	public:
		explicit DummySource(
			const std::string& unit_name,
			const Config& cfg,
			std::unique_ptr<CircularBufferIn<SampleT>> output,
			const SampleT sample = 0x0,
			const std::uint32_t block_processing_delay_us = 0
		);

	protected:
		void sourceProcedure() noexcept override;
	};

	//-------------------------------------------------------------------------------------------------
	// DummySink
	template<typename SampleT>
	class DummySink : public Sink<SampleT>
	{
		size_t block = 0;
	public:
		explicit DummySink(
			const std::string& unit_name,
			const Config& cfg,
			std::unique_ptr<CircularBufferOut<SampleT>> input
		);

	protected:
		void sinkProcedure() noexcept override;
	};

	//-------------------------------------------------------------------------------------------------
	DECLARE_SUPPORTED_AUDIO_TEMPLATES(DummySource);
	DECLARE_SUPPORTED_AUDIO_TEMPLATES(DummySink);

}

