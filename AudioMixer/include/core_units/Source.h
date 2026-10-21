#pragma once

/**
 * @file Source.h
 * @brief Base class for units that produce audio blocks.
 *
 * A Source owns an output endpoint and a reusable block buffer. Derived classes implement
 * sourceProcedure() to fill that buffer before the base processing loop publishes it.
 */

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
	/**
	 * @brief Abstract unit that generates audio blocks.
	 * @tparam SampleT Sample type for generated blocks.
	 *
	 * The base procedure calls sourceProcedure(), then publishes the reusable block buffer to the
	 * configured output endpoint. Derived implementations fill block_buffer_ in sourceProcedure().
	 */
	template<typename SampleT>
	class Source : public Unit
	{
	protected:
		/** @brief Reusable block filled by sourceProcedure() and published by procedure(). */
		Block<SampleT> block_buffer_;

	private:
		std::unique_ptr<CircularBufferIn<SampleT>> out_;
		std::atomic<bool> request_stop_;

	public:
		/**
		 * @brief Construct a source and take ownership of its producer endpoint.
		 * @param unit_name Diagnostic name for this unit.
		 * @param cfg Sample format and output-block configuration.
		 * @param output Endpoint used to publish generated blocks.
		 */
		explicit Source(
			const std::string& unit_name,
			const Config& cfg,
			std::unique_ptr<CircularBufferIn<SampleT>> output);

		/** @brief Request that the source emit its final block and stop. */
		void stopSource();

	protected:
		/** @brief Fill block_buffer_ with the next output block. */
		virtual void sourceProcedure() noexcept = 0;
		/** @brief Run sourceProcedure(), publish the block, and handle a stop request. */
		void procedure() noexcept override;
	};

	DECLARE_SUPPORTED_AUDIO_TEMPLATES(Source);
}
