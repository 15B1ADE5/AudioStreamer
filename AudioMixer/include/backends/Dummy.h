#pragma once

/**
 * @file Dummy.h
 * @brief Test source and sink units for exercising the pipeline.
 *
 * DummySource emits a configured constant sample and may delay between generated blocks.
 * DummySink consumes blocks without performing an output operation, making it useful for
 * exercising queueing and thread behavior.
 */

#include <core_units/Source.h>
#include <core_units/Sink.h>

namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// DummySource
	/**
	 * @brief Test source that repeatedly emits a constant sample value.
	 * @tparam SampleT Supported signed audio sample type.
	 *
	 * The optional delay is applied after generating each block and is specified in microseconds.
	 */
	template<typename SampleT>
	class DummySource : public Source<SampleT>
	{
		const SampleT sample_ = 0;
		const useconds_t delay_;

	public:
		/**
		 * @brief Construct a constant-valued source.
		 * @param unit_name Diagnostic unit name.
		 * @param cfg Output stream configuration.
		 * @param output Producer endpoint used to publish blocks.
		 * @param sample Constant sample value to emit on each channel.
		 * @param block_processing_delay_us Delay after each generated block, in microseconds.
		 */
		explicit DummySource(
			const std::string& unit_name,
			const Config& cfg,
			std::unique_ptr<CircularBufferIn<SampleT>> output,
			const SampleT sample = 0x0,
			const std::uint32_t block_processing_delay_us = 0
		);

	protected:
		/** @brief Fill the current output block with sample_. */
		void sourceProcedure() noexcept override;
	};

	//-------------------------------------------------------------------------------------------------
	// DummySink
	/**
	 * @brief Test sink that consumes blocks without performing output I/O.
	 * @tparam SampleT Supported signed audio sample type.
	 */
	template<typename SampleT>
	class DummySink : public Sink<SampleT>
	{
		size_t block = 0;
	public:
		/**
		 * @brief Construct a sink attached to an input endpoint.
		 * @param unit_name Diagnostic unit name.
		 * @param cfg Input stream configuration.
		 * @param input Consumer endpoint providing blocks.
		 */
		explicit DummySink(
			const std::string& unit_name,
			const Config& cfg,
			std::unique_ptr<CircularBufferOut<SampleT>> input
		);

	protected:
		/** @brief Consume the current input block; implementation may log or inspect it. */
		void sinkProcedure() noexcept override;
	};

	//-------------------------------------------------------------------------------------------------
	DECLARE_SUPPORTED_AUDIO_TEMPLATES(DummySource);
	DECLARE_SUPPORTED_AUDIO_TEMPLATES(DummySink);

}

