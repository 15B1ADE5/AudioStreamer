#pragma once

/**
 * @file PulseAudio.h
 * @brief PulseAudio Simple API source and sink backends.
 */

#include <core/Audio.h>
#include <core_units/Source.h>
#include <core_units/Sink.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

struct pa_sample_spec;
struct pa_simple;


namespace audio
{
	/**
	 * @brief Captures audio from a PulseAudio source and publishes audio blocks.
	 *
	 * The backend uses the blocking PulseAudio Simple API from its Unit worker
	 * thread. The configured sample rate and channel count are requested from
	 * PulseAudio; server-side conversion may be applied by PulseAudio itself.
	 *
	 * On a read error, this source logs the error, outputs one silent terminal
	 * block, and requests source shutdown.
	 *
	 * @tparam SampleT Internal signed sample type (`s16` or `s32`).
	 */
	template<typename SampleT>
	class PulseAudioSource : public Source<SampleT>
	{
		/// PulseAudio Simple API stream settings.
		pa_sample_spec* ss_ = nullptr;

		/// Opaque PulseAudio Simple API recording stream.
		pa_simple* stream_ = nullptr;

	public:
		/**
		 * @brief Construct a PulseAudio capture source.
		 * @param unit_name Unit/stream name displayed by PulseAudio.
		 * @param cfg Audio format and block configuration.
		 * @param output Output endpoint used to publish captured blocks.
		 * @throws std::invalid_argument if the requested audio configuration is invalid.
		 * @throws std::runtime_error if the PulseAudio stream cannot be opened.
		 */
		explicit PulseAudioSource(
			const std::string& unit_name,
			const Config& cfg,
			std::unique_ptr<CircularBufferIn<SampleT>> output
		);

		/// Release the PulseAudio recording stream. Stop and join the Unit first.
		~PulseAudioSource();

	protected:
		/// Read one configured block from PulseAudio.
		void sourceProcedure() noexcept override;
	};

	/**
	 * @brief Sends audio blocks to a PulseAudio playback sink.
	 *
	 * The backend uses the blocking PulseAudio Simple API from its Unit worker
	 * thread. Samples are written as contiguous interleaved PCM.
	 *
	 * When destroyed after its worker thread has stopped, the sink drains queued
	 * playback before releasing the PulseAudio stream.
	 *
	 * @tparam SampleT Internal signed sample type (`s16` or `s32`).
	 */
	template<typename SampleT>
	class PulseAudioSink : public Sink<SampleT>
	{
		/// PulseAudio Simple API stream settings.
		pa_sample_spec* ss_ = nullptr;

		/// Opaque PulseAudio Simple API playback stream.
		::pa_simple* stream_ = nullptr;

		/// Continue consuming upstream blocks after a playback error, to avoid blocking the producer.
		bool playback_failed_ = false;

	public:
		/**
		 * @brief Construct a PulseAudio playback sink.
		 * @param unit_name Unit/stream name displayed by PulseAudio.
		 * @param cfg Audio format and block configuration.
		 * @param input Input endpoint from which audio blocks are read.
		 * @param options Optional server and playback-device selection.
		 * @throws std::invalid_argument if the requested audio configuration is invalid.
		 * @throws std::runtime_error if the PulseAudio stream cannot be opened.
		 */
		explicit PulseAudioSink(
			const std::string& unit_name,
			const Config& cfg,
			std::unique_ptr<CircularBufferOut<SampleT>> input
		);

		/// Drain pending playback and release the PulseAudio stream.
		/// The Unit worker must already have stopped and been joined.
		~PulseAudioSink();

	protected:
		/// Write one configured block to PulseAudio.
		void sinkProcedure() noexcept override;
	};

	DECLARE_SUPPORTED_AUDIO_TEMPLATES(PulseAudioSource);
	DECLARE_SUPPORTED_AUDIO_TEMPLATES(PulseAudioSink);
}

