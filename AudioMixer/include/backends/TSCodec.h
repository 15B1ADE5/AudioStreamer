#pragma once

/**
 * @file TSCodec.h
 * @brief Reader, source, writer, and sink for the TSCodec binary audio format.
 *
 * The backend reads timestamped blocks from a TSCodec file, converts source samples into the
 * requested SampleT/output configuration, and provides timestamped frames to source or sink
 * adapters. Header structures describe the byte layout used by the implementation; their packed
 * representation follows the host endianness as required by the current format implementation.
 */

#include <memory>

#include <core/Audio.h>
#include <core_units/Source.h>
#include <core_units/Sink.h>
#include <helpers/TS.h>
#include <helpers/File.h>
#include <helpers/interpolation.h>


#include <cassert>
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <string>
#include <sys/types.h>
#include <vector>

namespace audio
{
	/** @brief An audio frame associated with the timestamp at which it occurs. */
	template<typename SampleT>
	struct FrameTS
	{
		/** @brief Audio frame payload. */
		Frame<SampleT> frame;
		/** @brief Timestamp associated with the frame. */
		TS ts;
	};

	//-------------------------------------------------------------------------------------------------
	// TSCodec
	/** @brief TSCodec file-header revision selection. */
	enum TSCodecRevision
	{
		Original, /**< Original header format without a channel-count field. */
		V2,       /**< V2 header format including a channel-count field. */
		Auto      /**< Choose a revision based on output configuration in the writer. */
	};

	/** @brief NUL-terminated magic signature for the original TSCodec revision. */
	inline static constexpr char tscodec_header_magic[] = "ts-codec";
	/** @brief NUL-terminated magic signature for TSCodec V2. */
	inline static constexpr char tscodec_header_magic_v2[] = "ts-codec_v2";


	/**
	 * @brief Packed header used by the original TSCodec revision, following the magic signature.
	 * @note sample_size is interpreted by the reader as bits per sample; writer/reader agreement is required.
	 */
	struct TSCodecHeader
	{
		uint32_t sample_rate; /**< Sample rate in frames per second. */
		uint16_t sample_size; /**< Sample width field; the reader treats it as bits per sample. */
	} __attribute__((__packed__));

	/** @brief Packed V2 header, including the channel count. */
	struct TSCodecHeaderV2
	{
		uint32_t sample_rate; /**< Sample rate in frames per second. */
		uint16_t sample_size; /**< Sample width in bits per sample. */
		uint16_t channels;    /**< Number of samples per frame. */
	} __attribute__((__packed__));

	/**
	 * @brief Packed header for a timestamped data block.
	 * @details block_size includes this header and the audio payload, in bytes.
	 */
	struct TSCodecBlockHeader
	{
		uint32_t time_s;     /**< Whole-second timestamp for the block. */
		uint32_t time_us;    /**< Microsecond part of the block timestamp. */
		uint32_t block_size; /**< Total block size in bytes, including this header. */
	} __attribute__((__packed__));


	//-------------------------------------------------------------------------------------------------
	// TSCodecSource
	/**
	 * @brief Decode timestamped TSCodec frames and resample them at requested timestamps.
	 * @tparam SampleT Internal signed sample type.
	 *
	 * The reader owns the input file. acquireNextFrame() seeks the buffered input timeline and
	 * interpolates a frame for the requested timestamp. The output frame's channel count is taken
	 * from the output Config supplied at construction.
	 */
	template<typename SampleT>
	class TSCodecSourceReader
	{
		// Settings
		ReadFile input_file_;
		Config input_cfg_;
		std::size_t input_frame_size_;

		// Input data
		std::vector<std::uint8_t> input_header_buffer_ = std::vector<std::uint8_t>(sizeof(TSCodecBlockHeader) );
		std::vector<std::uint8_t> input_data_buffer_;
		std::size_t input_data_buffer_byte_ = 0;
		bool input_data_end_ = false;
		Frame<SampleT> input_frame_buf_ = Frame<SampleT>(0);


		// Buffered data
		FrameTS<SampleT> buffered_frame_0;
		FrameTS<SampleT> buffered_frame_1;

		// Time sync
		TS input_ts_step_;
		TS input_ts_current_;
	
	public:
		/**
		 * @brief Open and initialize a TSCodec input for the requested output configuration.
		 * @param output_cfg Configuration of frames requested from acquireNextFrame().
		 * @param file_path Path to the TSCodec input file.
		 */
		explicit TSCodecSourceReader(
			const Config& output_cfg,
			const std::string& file_path
			);

	
	private:
		// File Header reading
		template<typename HeaderT>
		/** @brief Read and deserialize one fixed-size file-header structure. */
		HeaderT readHeaderData();
		/** @brief Validate and apply sample-format fields from a file header. */
		void importHeaderData(
			std::uint32_t sample_rate,
			std::uint16_t sample_size,
			std::uint16_t channels = 0
			);
		/** @brief Read and validate the file magic and format header. */
		void readHeader();

		// Data reading procedures
		/** @brief Read a block header and return its payload size. */
		bool readNextBlockHeader(std::size_t& block_payload_size);
		/** @brief Read the payload for the next block. */
		bool readNextBlock();
		/** @brief Decode the next frame from the buffered payload. */
		bool extractNextFrame();
		/** @brief Decode a frame and convert it to the requested output frame dimensions. */
		bool extractAndRescaleNextFrame(Frame<SampleT>& frame);
		/** @brief Shift the two-frame interpolation window and load another decoded frame. */
		bool loadNextFrameToBuffer();

	public:
		/** @brief Produce an interpolated frame at ts; returns false when no further frame can be acquired. */
		bool acquireNextFrame(Frame<SampleT>& frame, const TS& ts);


	};


	/**
	 * @brief Source unit that reads a TSCodec file onto the configured output timeline.
	 * @tparam SampleT Internal signed sample type.
	 *
	 * The source uses ts_sync as the first output timestamp and fills output blocks by requesting
	 * timestamp-aligned frames from TSCodecSourceReader.
	 */
	template<typename SampleT>
	class TSCodecSource : public Source<SampleT>
	{
		// Settings
		const Config output_cfg_;
		const SampleT output_fallback_sample_;

		// Input data
		TSCodecSourceReader<SampleT> reader_;
		bool input_data_last_frame_end_ = false;

		// Output data
		Frame<SampleT> output_frame_buf_;
		bool output_last_block_written_ = false;

		// Time sync
		const TS output_ts_step_;
		TS output_ts_current_;

	public:
		/**
		 * @brief Construct a TSCodec source attached to an output endpoint.
		 * @param unit_name Diagnostic unit name.
		 * @param cfg Output stream configuration.
		 * @param output Endpoint used to publish output blocks.
		 * @param ts_sync Timestamp of the first output frame.
		 * @param file_path Path to the input TSCodec file.
		 * @param fallback_sample Sample value used after input data is exhausted.
		 */
		explicit TSCodecSource(
			const std::string& unit_name,
			const Config& cfg,
			std::unique_ptr<CircularBufferIn<SampleT>> output,
			const TS ts_sync,
			const std::string& file_path,
			const SampleT fallback_sample = 0x0
			);


	protected:
		/** @brief Fill the next output block with timestamp-aligned source samples. */
		void sourceProcedure() noexcept override;

	};

	//-------------------------------------------------------------------------------------------------
	// TSCodecSink
	/**
	 * @brief Encode timestamped frames into a TSCodec output file.
	 * @tparam SampleT Internal signed sample type.
	 *
	 * processNewWindow() interpolates output-rate frames between two timestamped input frames.
	 * The writer buffers frames into output blocks and writes file headers and block headers.
	 */
	template<typename SampleT>
	class TSCodecSourceWriter
	{
		// Settings
		WriteFile output_file_;
		Config output_cfg_;
		const TSCodecRevision output_rev_;

		// Buffered data
		Frame<SampleT> output_frame_tmp;
		const std::size_t output_block_data_size_;
		std::vector<std::uint8_t> output_block_data_buffer_;
		std::size_t output_block_data_buffer_byte_ = sizeof(TSCodecBlockHeader);
		bool output_new_block_started_ = true;
		TS output_new_block_ts_ = TS();

		// Time sync
		const TS output_ts_step_;
		TS output_ts_current_;
	
	public:
		/**
		 * @brief Open an output file and write its format header.
		 * @param output_cfg Output file's sample rate, format, channel count, and block dimensions.
		 * @param file_path Path to the output file; existing contents are truncated by WriteFile.
		 * @param output_ts_start Timestamp assigned to the first output frame.
		 * @param codec_revision Header revision to write, or Auto to choose from output_cfg.
		 */
		explicit TSCodecSourceWriter(
			const Config& output_cfg,
			const std::string& file_path,
			const TS& output_ts_start,
			const TSCodecRevision codec_revision = TSCodecRevision::Auto
			);

		/** @brief Finalize any buffered partial block. */
		~TSCodecSourceWriter();

		/** @brief Write any pending partial block. */
		void flush();
	
	private:
		/** @brief Serialize the selected TSCodec file header. */
		void writeHeader();
		/** @brief Serialize the buffered audio block and its timestamp header. */
		void writeBlock();
		/** @brief Convert and append one output frame to the pending file block. */
		void insertNewFrame(const Frame<SampleT>& frame);

	public:
		/** @brief Encode output-rate frames whose timestamps fall within the supplied input-frame window. */
		void processNewWindow(const FrameTS<SampleT>& input_frame_0, const FrameTS<SampleT>& input_frame_1);
	};


	/**
	 * @brief Sink unit that writes consumed blocks to a TSCodec file.
	 * @tparam SampleT Internal signed sample type.
	 *
	 * Converts the input stream into timestamped frames and forwards them to TSCodecSourceWriter,
	 * which performs output-rate interpolation and serialization.
	 */
	template<typename SampleT>
	class TSCodecSink : public Sink<SampleT>
	{
		// Settings
		const Config input_cfg_;

		// Buffered data
		FrameTS<SampleT> input_frame_rescaled_0_;
		FrameTS<SampleT> input_frame_rescaled_1_;

		// Time sync
		const TS input_ts_step_;
		TS input_ts_current_;

		// Output
		TSCodecSourceWriter<SampleT> writer_;
		
	public:
		/**
		 * @brief Construct a TSCodec sink with input and output timeline settings.
		 * @param unit_name Diagnostic unit name.
		 * @param cfg Input stream configuration.
		 * @param input Endpoint from which input blocks are consumed.
		 * @param ts_sync Timestamp assigned to the first input frame.
		 * @param file_path Path to the TSCodec output file.
		 * @param output_cfg Output file configuration.
		 * @param output_ts_start Timestamp of the first output frame.
		 * @param codec_revision Output header revision, or Auto to choose from output_cfg.
		 * @param fallback_sample Fallback value used when channel counts differ.
		 */
		explicit TSCodecSink(
			const std::string& unit_name,
			const Config& cfg,
			std::unique_ptr<CircularBufferOut<SampleT>> input,
			const TS ts_sync,
			const std::string& file_path,
			const Config& output_cfg,
			const TS output_ts_start,
			const TSCodecRevision codec_revision = TSCodecRevision::Auto,
			const SampleT fallback_sample = 0x0
			);

	private:
		/** @brief Update the frame window and pass it to the writer for interpolation and serialization. */
		void pushNextFrame(const Frame<SampleT>& frame, const TS& ts);

	protected:
		/** @brief Convert the current input block into timestamped frames and write them. */
		void sinkProcedure() noexcept override;

	};


	DECLARE_SUPPORTED_AUDIO_TEMPLATES(TSCodecSourceReader);
	DECLARE_SUPPORTED_AUDIO_TEMPLATES(TSCodecSource);
	DECLARE_SUPPORTED_AUDIO_TEMPLATES(TSCodecSourceWriter);
	DECLARE_SUPPORTED_AUDIO_TEMPLATES(TSCodecSink);

}
