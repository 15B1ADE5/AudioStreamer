#pragma once

#include <memory>

#include <core/Audio.h>
#include <core_units/Source.h>
#include <core_units/Sink.h>
#include <helpers/TS.h>
#include <helpers/File.h>
#include <helpers/interpolation.h>

#include <stdio.h>

#include <cassert>
#include <cstdint>
#include <cstddef>
#include <algorithm>
#include <cstring>
#include <iterator>
#include <string>
#include <stdexcept>
#include <sys/types.h>
#include <vector>

namespace audio
{
	template<typename SampleT>
	struct FrameTS
	{
		Frame<SampleT> frame;
		TS ts;
	};

	//-------------------------------------------------------------------------------------------------
	// TSCodec
	enum TSCodecRevision
	{
		Original,
		V2,
		Auto
	};

	inline static constexpr char tscodec_header_magic[] = "ts-codec";
	inline static constexpr char tscodec_header_magic_v2[] = "ts-codec_v2";


	struct TSCodecHeader
	{
		uint32_t sample_rate;
		uint16_t sample_size;
	} __attribute__((__packed__));

	struct TSCodecHeaderV2
	{
		uint32_t sample_rate;
		uint16_t sample_size;
		uint16_t channels;
	} __attribute__((__packed__));

	struct TSCodecBlockHeader
	{
		uint32_t time_s;
		uint32_t time_us;
		uint32_t block_size;
	} __attribute__((__packed__));


	//-------------------------------------------------------------------------------------------------
	// TSCodecSource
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
		explicit TSCodecSourceReader(
			const Config& output_cfg,
			const std::string& file_path
			);

	
	private:
		// File Header reading
		template<typename HeaderT>
		HeaderT readHeaderData();

		void importHeaderData(
			std::uint32_t sample_rate,
			std::uint16_t sample_size,
			std::uint16_t channels = 0
			);

		void readHeader();

		// Data reading procedures
		bool readNextBlockHeader(std::size_t& block_payload_size);

		bool readNextBlock();

		bool extractNextFrame();

		bool extractAndRescaleNextFrame(Frame<SampleT>& frame);

		bool loadNextFrameToBuffer();

	
	public:
		bool acquireNextFrame(Frame<SampleT>& frame, const TS& ts);


	};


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
		explicit TSCodecSource(
			const std::string& unit_name,
			const Config& cfg,
			std::unique_ptr<CircularBufferIn<SampleT>> output,
			const TS ts_sync,
			const std::string& file_path,
			const SampleT fallback_sample = 0x0
			);


	protected:
		void sourceProcedure() noexcept override;

		
		
	};

	//-------------------------------------------------------------------------------------------------
	// TSCodecSink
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
		explicit TSCodecSourceWriter(
			const Config& output_cfg,
			const std::string& file_path,
			const TS& output_ts_start,
			const TSCodecRevision codec_revision = TSCodecRevision::Auto
			);

		~TSCodecSourceWriter();

		void flush();

	
	private:
		void writeHeader();

		void writeBlock();

		void insertNewFrame(const Frame<SampleT>& frame);


	public:
		void processNewWindow(const FrameTS<SampleT>& input_frame_0, const FrameTS<SampleT>& input_frame_1);


	};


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
		void pushNextFrame(const Frame<SampleT>& frame, const TS& ts);


	protected:
		void sinkProcedure() noexcept override;


	};


	DECLARE_SUPPORTED_AUDIO_TEMPLATES(TSCodecSourceReader);
	DECLARE_SUPPORTED_AUDIO_TEMPLATES(TSCodecSource);
	DECLARE_SUPPORTED_AUDIO_TEMPLATES(TSCodecSourceWriter);
	DECLARE_SUPPORTED_AUDIO_TEMPLATES(TSCodecSink);

}
