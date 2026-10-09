#pragma once

#include <core_units/Source.h>
#include <core_units/Sink.h>
#include <helpers/TS.h>
#include <helpers/File.h>

#include <cstdint>
#include <algorithm>
#include <cstring>
#include <iterator>
#include <string>
#include <stdexcept>
#include <vector>

namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// TSCodec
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


	// TSCodecSource
	template<typename SampleT>
	class TSCodecSource : public Source<SampleT>
	{
		const Config cfg_;
		const TS ts_start_;
		TS ts_current_;

		ReadFile file_;
		Config source_cfg_;

	public:
		explicit TSCodecSource(
			const std::string& unit_name,
			const Config& cfg,
			std::unique_ptr<CircularBufferIn<SampleT>> output,
			const TS ts_start,
			const std::string& file_path
		)
			: Source<SampleT>(unit_name, cfg, std::move(output) )
			, cfg_(cfg)
			, ts_start_(ts_start)
			, ts_current_(ts_start)
			, file_(file_path)
		{
			readHeader();
		}

	protected:
		void sourceProcedure() noexcept override
		{
			auto data = file_.read(sizeof(TSCodecBlockHeader) );
			TSCodecBlockHeader header;
			if(data.size() < sizeof(TSCodecBlockHeader) )
			{
				return;
			}
			std::memcpy(&header, data.data(), sizeof(TSCodecBlockHeader) );


			
			data = file_.read(header.block_size - sizeof(TSCodecBlockHeader) );
			for(size_t frame = 0; frame < (data.size() / sizeof(SampleT) ); ++frame)
			{
				SampleT sample_t;
				std::memcpy(&sample_t, data.data() + sizeof(SampleT) * frame, sizeof(SampleT) );

				for(size_t ch = 0; ch < cfg_.channels_per_frame; ++ch)
				{
					Source<SampleT>::block_buffer_.sample(frame, ch) = sample_t;
				}
			}
		}
		
		void readHeader()
		{
			// magic
			auto data_magic = file_.read(sizeof(tscodec_header_magic) );
			if(!std::equal(
				data_magic.begin(), data_magic.end(),
				std::begin(tscodec_header_magic), std::end(tscodec_header_magic)
			) )
			{
				throw std::runtime_error("TSCodecSource: HeaderError: Invalid TSCodec magic");
			}

			// header
			TSCodecHeader header;
			auto data_header = file_.read(sizeof(header) );
			if(sizeof(header) != data_header.size() )
			{
				throw std::runtime_error("TSCodecSource: HeaderError: Failed to read");
			}

			std::memcpy(&header, data_header.data(), data_header.size() );
			
			if(header.sample_rate != cfg_.sample_rate)
			{
				throw std::runtime_error("File sample rate differs from Mixer's configuration: oversampling and undersampling are not supported yet");
			}
			
			if(header.sample_size != static_cast<std::uint16_t>(cfg_.sample_type) )
			{
				throw std::runtime_error("File sample type differs from Mixer's configuration: sample conversion not supported is yet");
			}
		}


	};

	// TSCodecSink
	template<typename SampleT>
	class TSCodecSink : public Sink<SampleT>
	{
		const Config cfg_;
		const TS ts_start_;
		TS ts_current_;
		const TS ts_increment_;
		const TS ts_block_increment_;

		WriteFile file_;
		const Config target_cfg_;

	public:
		explicit TSCodecSink(
			const std::string& unit_name,
			const Config& cfg,
			std::unique_ptr<CircularBufferOut<SampleT>> input,
			const TS ts_start,
			const std::string& file_path,
			const Config& target_cfg
		)
			: Sink<SampleT>(unit_name, cfg, std::move(input) )
			, cfg_(cfg)
			, ts_start_(ts_start)
			, ts_current_(ts_start)
			, ts_increment_(TS(1, 0) / target_cfg.sample_rate)
			, ts_block_increment_( (TS(1, 0) / target_cfg.sample_rate) * target_cfg.block_size)
			, file_(file_path)
			, target_cfg_(target_cfg)
		{
			writeHeader();
		}

	protected:
		void sinkProcedure() noexcept override
		{
			std::vector<std::uint8_t> data(
				sizeof(TSCodecBlockHeader) +
				sizeof_sample(target_cfg_.sample_type) * target_cfg_.block_size
			);

			// header
			TSCodecBlockHeader header {
				.time_s = ts_current_.s,
				.time_us = ts_current_.us,
				.block_size = static_cast<std::uint32_t>(data.size() )
			};
			std::memcpy(data.data(), &header, sizeof(TSCodecBlockHeader) );

			// samples
			for(size_t frame = 0; frame < cfg_.block_size; ++frame)
			{
				uint64_t sample_t = 0;
				
				for(size_t ch = 0; ch < cfg_.channels_per_frame; ++ch)
				{
					sample_t += Sink<SampleT>::block_buffer_.sample(frame, ch);
				}
				
				const SampleT sample_out = static_cast<SampleT>(sample_t / cfg_.channels_per_frame);
				std::memcpy(data.data() + sizeof(TSCodecBlockHeader) + sizeof(SampleT) * frame, &sample_out, sizeof(SampleT) );
			}

			// finish
			file_.write(data);
			ts_current_ += ts_block_increment_;
		}

		virtual void writeHeader()
		{
			// magic
			file_.write(std::vector<std::uint8_t>(
				tscodec_header_magic,
				tscodec_header_magic + sizeof(tscodec_header_magic)
			) );

			// header
			TSCodecHeader header {
				.sample_rate = target_cfg_.sample_rate,
				.sample_size = static_cast<std::uint16_t>(target_cfg_.sample_type)
			};
			std::vector<std::uint8_t> data(sizeof(header) );
			std::memcpy(data.data(), &header, sizeof(header) );
			file_.write(data);
		}

	};

}
