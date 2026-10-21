#pragma once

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
		)
			: input_file_(file_path)
			, buffered_frame_0( {.frame = Frame<SampleT>(output_cfg), .ts=TS() } )
			, buffered_frame_1( {.frame = Frame<SampleT>(output_cfg), .ts=TS() } )
		{
			readHeader();
			input_data_end_ = !readNextBlock();
			if(!input_data_end_)
			{
				input_data_end_ |= !loadNextFrameToBuffer();
			}
		}
	
	private:
		// File Header reading 
		template<typename HeaderT>
		HeaderT readHeaderData()
		{
			HeaderT header;
			auto data_header = input_file_.readAndCheckError(sizeof(header) );
			if(sizeof(header) != data_header.size() )
			{
				throw std::runtime_error(std::format("TSCodecSource: File '{}': Header error: Failed to read", input_file_.path) );
			}
			std::memcpy(&header, data_header.data(), data_header.size() );
			
			return header;
		}

		void importHeaderData(
			std::uint32_t sample_rate,
			std::uint16_t sample_size,
			std::uint16_t channels = 0
		)
		{
			if(!checkSampleTypeEnum(static_cast<std::uint8_t>(sample_size) ) )
			{
				// printf("Sample size: %u\n", sample_size);
				throw std::runtime_error(std::format("TSCodecSource: File '{}': Header error: Invalid/Unsupported sample size", input_file_.path) );
			}

			input_cfg_ = Config(
				static_cast<std::size_t>(sample_rate),
				static_cast<std::size_t>(sample_size) / 8,
				channels ? static_cast<std::size_t>(channels) : 1
			);

			input_frame_size_ = input_cfg_.channels_per_frame * input_cfg_.sample_size;

			input_frame_buf_ = Frame<SampleT>(input_cfg_.channels_per_frame);

			input_ts_step_ = TS(1, 0) / input_cfg_.sample_rate;

			printf("\n[TSCodec Header] ('%s')\n", input_file_.path.c_str() );
			printf("cfg.sample_size: %zu\n", input_cfg_.sample_size);
			printf("cfg.sample_rate: %u\n", input_cfg_.sample_rate);
			printf("cfg.channels_per_frame: %zu\n", input_cfg_.channels_per_frame);
			printf("input_frame_size_: %zu\n", input_frame_size_);
			printf("input_ts_step_: (%u, %u)\n", input_ts_step_.s, input_ts_step_.us);

		}

		void readHeader()
		{
			// magic
			auto data_magic = input_file_.readAndCheckError(sizeof(tscodec_header_magic) );
			if(std::equal(
				data_magic.begin(), data_magic.end(),
				std::begin(tscodec_header_magic), std::end(tscodec_header_magic)
			) )
			{
				auto header = readHeaderData<TSCodecHeader>();
				importHeaderData(header.sample_rate, header.sample_size);
			}
			else
			{
				auto data_magic_tail = input_file_.readAndCheckError(sizeof(tscodec_header_magic_v2) - sizeof(tscodec_header_magic) );
				data_magic.insert( data_magic.end(), data_magic_tail.begin(), data_magic_tail.end() );
				if(!std::equal(
					data_magic.begin(), data_magic.end(),
					std::begin(tscodec_header_magic_v2), std::end(tscodec_header_magic_v2)
				) )
				{
					throw std::runtime_error("TSCodecSource: HeaderError: Invalid TSCodec magic");
				}

				auto header = readHeaderData<TSCodecHeaderV2>();
				importHeaderData(header.sample_rate, header.sample_size, header.channels);
			}
		}

		// Data reading procedures
		bool readNextBlockHeader(std::size_t& block_payload_size)
		{
			// printf("-- readNextBlockHeader()\n");
			
			auto res = input_file_.read(input_header_buffer_, sizeof(TSCodecBlockHeader) );
			// printf("-- readNextBlockHeader() : input_header_buffer_.size() = %zu\n", input_header_buffer_.size() );

			// printf("-- readNextBlockHeader() : res = %zi\n", res);
			if( (res < 0) || (static_cast<std::size_t>(res) != sizeof(TSCodecBlockHeader) ) )
			{
				// printf("readNextBlockHeader() = false\n");
				return false;
			}
			
			TSCodecBlockHeader header;
			std::memcpy(&header, input_header_buffer_.data(), sizeof(TSCodecBlockHeader) );
			// printf("-- readNextBlockHeader() : header.block_size = %u\n", header.block_size);

			if(header.block_size < sizeof(TSCodecBlockHeader) )
			{
				printf("Error: in some block header read: block_size is smaller than block header size\n");
				// printf("readNextBlockHeader() = false\n");
				return false;
			}

			block_payload_size = static_cast<std::size_t>(header.block_size) - sizeof(TSCodecBlockHeader);

			if(block_payload_size % input_frame_size_ != 0)
			{
				// ToDo: possible log error or Source termination
				printf("Warning: some block from source file is not aligned, ignoring last frame from that block\n");
			}

			input_ts_current_ = TS(header.time_s, header.time_us);
			// printf("-- readNextBlockHeader() : input_ts_current_ = (%u, %u)\n", input_ts_current_.s, input_ts_current_.us);

			// printf("readNextBlockHeader() = true\n");
			return true;
		}

		bool readNextBlock()
		{
			std::size_t data_size;
			if(!readNextBlockHeader(data_size) )
			{
				// printf("readNextBlock() = false\n");
				return false;
			}
			
			input_data_buffer_.resize(data_size);

			auto res = input_file_.read(input_data_buffer_, data_size);
			if( (res < 0) || (static_cast<std::size_t>(res) != data_size) )
			{
				// printf("readNextBlock() = false\n");
				return false;
			}

			// printf("readNextBlock() = true\n");
			return true;
		}

		bool extractNextFrame()
		{
			if(input_data_end_)
			{
				// printf("extractNextFrame() = false\n");
				return false;
			}
			if( (input_data_buffer_byte_ + input_frame_size_) <= input_data_buffer_.size() )
			{
				for(std::size_t ch = 0; ch < input_cfg_.channels_per_frame; ++ch)
				{
					switch(input_cfg_.sample_type)
					{
					case SampleType::S8 :
						{
							s8 in_sample_t;
							memcpy(&in_sample_t, input_data_buffer_.data() + input_data_buffer_byte_ + sizeof(s8) * ch, sizeof(s8) );
							input_frame_buf_.sample(ch) = rescaleSample<s8, SampleT>(in_sample_t);
						}
						break;

					case SampleType::S16:
						{
							s16 in_sample_t;
							memcpy(&in_sample_t, input_data_buffer_.data() + input_data_buffer_byte_ + sizeof(s16) * ch, sizeof(s16) );
							input_frame_buf_.sample(ch) = rescaleSample<s16, SampleT>(in_sample_t);
						}
						break;

					case SampleType::S32:
						{
							s32 in_sample_t;
							memcpy(&in_sample_t, input_data_buffer_.data() + input_data_buffer_byte_ + sizeof(s32) * ch, sizeof(s32) );
							input_frame_buf_.sample(ch) = rescaleSample<s32, SampleT>(in_sample_t);
						}
						break;

					}
				}
				input_data_buffer_byte_ += input_frame_size_;
			}
			else if(readNextBlock() )
			{
				input_data_buffer_byte_ = 0;
				return extractNextFrame();
			}
			else
			{
				input_data_end_ = true;
				// printf("extractNextFrame() = false; input_data_end_ = true\n");
				return false;
			}
			// printf("extractNextFrame() = true\n");
			return true;
		}

		bool extractAndRescaleNextFrame(Frame<SampleT>& frame)
		{
			if(extractNextFrame() )
			{
				if(input_frame_buf_.channels_per_frame == frame.channels_per_frame)
				{
					frame.samples = input_frame_buf_.samples;
				}
				else
				{
					double sample_sum_t = .0;
					for(std::size_t ch = 0; ch < input_frame_buf_.channels_per_frame; ++ch)
					{
						sample_sum_t += static_cast<double>(input_frame_buf_.sample(ch) );
					}
					SampleT sample_t = static_cast<SampleT>(sample_sum_t / input_frame_buf_.channels_per_frame);
	
					for(std::size_t ch = 0; ch < frame.channels_per_frame; ++ch)
					{
						frame.sample(ch) = sample_t;
					}
				}
				// printf("readAndRescaleNextFrame() = false\n");
				return true;
			}
			// printf("readAndRescaleNextFrame() = true\n");
			return false;
		}

		bool loadNextFrameToBuffer()
		{
			buffered_frame_0.frame.samples = buffered_frame_1.frame.samples;
			buffered_frame_0.ts = buffered_frame_1.ts;

			bool res = extractAndRescaleNextFrame(buffered_frame_1.frame);
			
			buffered_frame_1.ts = input_ts_current_;
			input_ts_current_ += input_ts_step_;

			return res;
		}
	
	public:
		bool acquireNextFrame(Frame<SampleT>& frame, const TS& ts)
		{
			// printf("acquireNextFrame() : ts = (%u, %u)\n", ts.s, ts.us);
			// printf("acquireNextFrame() : f0.ts = (%u, %u)\n", buffered_frame_0.ts.s, buffered_frame_0.ts.us);
			// printf("acquireNextFrame() : f1.ts = (%u, %u)\n", buffered_frame_1.ts.s, buffered_frame_1.ts.us);
			while( (ts < buffered_frame_0.ts) || (ts > buffered_frame_1.ts) )
			{
				if(!loadNextFrameToBuffer() )
				{
					// printf("exit\n---\n");
					return false;
				}
			}
			
			for(std::size_t ch = 0; ch < buffered_frame_1.frame.channels_per_frame; ++ch)
			{
				frame.sample(ch) = interplolateLinear<SampleT>(
					buffered_frame_0.frame.sample(ch),
					buffered_frame_0.ts,
					buffered_frame_1.frame.sample(ch),
					buffered_frame_1.ts,
					ts
				);
				// printf("0x%04X, ", frame.sample(ch) );
			}
			// printf("\n---\n");
			return true;
		}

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
		)
			: Source<SampleT>(unit_name, cfg, std::move(output) )
			, output_cfg_(cfg)
			, output_fallback_sample_(fallback_sample)
			, reader_(cfg, file_path)
			, output_frame_buf_(cfg)
			, output_ts_step_(TS(1, 0) / cfg.sample_rate)
			, output_ts_current_(ts_sync)
		{
			for(std::size_t ch = 0; ch < output_frame_buf_.channels_per_frame; ++ch)
			{
				output_frame_buf_.sample(ch) = output_fallback_sample_;
			}
		}

	protected:
		void sourceProcedure() noexcept override
		{
			if(output_last_block_written_)
			{
				return;
			}

			if(!input_data_last_frame_end_)
			{
				for(size_t f = 0; f < output_cfg_.block_size; ++f)
				{
					if(!input_data_last_frame_end_)
					{
						input_data_last_frame_end_ |= !reader_.acquireNextFrame(output_frame_buf_, output_ts_current_);

						if(input_data_last_frame_end_)
						{
							for(std::size_t ch = 0; ch < output_frame_buf_.channels_per_frame; ++ch)
							{
								output_frame_buf_.sample(ch) = output_fallback_sample_;
							}
						}
					}
					Source<SampleT>::block_buffer_.copyIn(output_frame_buf_, f);

					output_ts_current_ += output_ts_step_;
				}
			}
			else
			{
				for(size_t f = 0; f < output_cfg_.block_size; ++f)
				{
					Source<SampleT>::block_buffer_.copyIn(output_frame_buf_, f);
				}
				output_last_block_written_ = true;
			}
		}
		
		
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
		)
			: output_file_(file_path)
			, output_cfg_(output_cfg)
			, output_rev_(
				(codec_revision == TSCodecRevision::Auto) ?
				(output_cfg.channels_per_frame > 1) ? TSCodecRevision::V2 : TSCodecRevision::Original :
				codec_revision)
			, output_frame_tmp(output_cfg.channels_per_frame)
			, output_block_data_size_(sizeof(TSCodecBlockHeader) + output_cfg.sample_size * output_cfg.channels_per_frame * output_cfg.block_size)
			, output_block_data_buffer_(output_block_data_size_)
			, output_ts_step_(TS(1, 0) / output_cfg.sample_rate)
			, output_ts_current_(output_ts_start)
		{
			writeHeader();
		}

		~TSCodecSourceWriter()
		{
			flush();
		}

		void flush()
		{
			if(!output_new_block_started_)
			{
				writeBlock();
			}
		}
	
	private:
		void writeHeader()
		{
			if(output_rev_ == TSCodecRevision::Original)
			{
				// magic
				output_file_.writeAndCheckError(std::vector<std::uint8_t>(
					tscodec_header_magic,
					tscodec_header_magic + sizeof(tscodec_header_magic)
				) );
	
				// header
				TSCodecHeader header {
					.sample_rate = output_cfg_.sample_rate,
					.sample_size = static_cast<std::uint16_t>(sizeOfSample(output_cfg_.sample_type) )
				};

				std::vector<std::uint8_t> data(sizeof(header) );
				std::memcpy(data.data(), &header, sizeof(header) );
				output_file_.writeAndCheckError(data);
			}
			if(output_rev_ == TSCodecRevision::V2)
			{
				// magic
				output_file_.writeAndCheckError(std::vector<std::uint8_t>(
					tscodec_header_magic_v2,
					tscodec_header_magic_v2 + sizeof(tscodec_header_magic_v2)
				) );
	
				// header
				TSCodecHeaderV2 header {
					.sample_rate = output_cfg_.sample_rate,
					.sample_size = static_cast<std::uint16_t>(sizeOfSample(output_cfg_.sample_type) * 8),
					.channels = static_cast<uint16_t>(output_cfg_.channels_per_frame)
				};

				std::vector<std::uint8_t> data(sizeof(header) );
				std::memcpy(data.data(), &header, sizeof(header) );
				output_file_.writeAndCheckError(data);
			}
			else
			{
				throw std::logic_error("TSCodecSink: Error: Unsupported codec revision");
			}
		}

		void writeBlock()
		{
			// Prepare header
			TSCodecBlockHeader header {
				.time_s = output_new_block_ts_.s,
				.time_us = output_new_block_ts_.us,
				.block_size = static_cast<uint32_t>(output_block_data_buffer_byte_)
			};
			std::memcpy(output_block_data_buffer_.data(), &header, sizeof(TSCodecBlockHeader) );

			// Write to file
			if(output_file_.write(output_block_data_buffer_) < 0)
			{
				printf("Error occured while writing to TSCodec file\n");
			}

			output_block_data_buffer_byte_ = sizeof(TSCodecBlockHeader);
			output_new_block_started_ = true;
		}

		void insertNewFrame(const Frame<SampleT>& frame)
		{
			assert( (
				void("TSCodecSourceWriter: Error: output buffer overflow"),
				(output_block_data_buffer_byte_ + output_cfg_.sample_size * output_cfg_.channels_per_frame <= output_block_data_size_)
			) );

			// Write frame to data buffer
			for(std::size_t ch = 0; ch < output_cfg_.channels_per_frame; ++ch)
			{
				switch(output_cfg_.sample_type)
				{
				case SampleType::S8:
					{
						s8 sample_t = rescaleSample<s8, SampleT>(frame.sample(ch) );
						memcpy(output_block_data_buffer_.data() + output_block_data_buffer_byte_, &sample_t, sizeof(s8) );
					}
					break;

				case SampleType::S16:
					{
						s16 sample_t = rescaleSample<s16, SampleT>(frame.sample(ch) );
						memcpy(output_block_data_buffer_.data() + output_block_data_buffer_byte_, &sample_t, sizeof(s16) );
					}
					break;

				case SampleType::S32:
					{
						s32 sample_t = rescaleSample<s32, SampleT>(frame.sample(ch) );
						memcpy(output_block_data_buffer_.data() + output_block_data_buffer_byte_, &sample_t, sizeof(s32) );
					}
					break;
				}
				output_block_data_buffer_byte_ += output_cfg_.sample_size;
			}

			// Flush data from buffer if full
			if(output_block_data_buffer_byte_ >= output_block_data_size_)
			{
				writeBlock();
			}
		}

	public:
		void processNewWindow(const FrameTS<SampleT>& input_frame_0, const FrameTS<SampleT>& input_frame_1)
		{
			while( (output_ts_current_ >= input_frame_0.ts) && (output_ts_current_ <= input_frame_1.ts) )
			{
				if(output_new_block_started_)
				{
					output_new_block_ts_ = output_ts_current_;
					output_new_block_started_ = false;
				}

				// printf("output_ts_current_: (%u, %u)\n", output_ts_current_.s, output_ts_current_.us);
				for(std::size_t ch = 0; ch < output_cfg_.channels_per_frame; ++ch)
				{
					output_frame_tmp.sample(ch) = interplolateLinear<SampleT>(
						input_frame_0.frame.sample(ch),
						input_frame_0.ts,
						input_frame_1.frame.sample(ch),
						input_frame_1.ts,
						output_ts_current_
					);
				}
				insertNewFrame(output_frame_tmp);
				
				output_ts_current_ += output_ts_step_;
			}
		}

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
		)
			: Sink<SampleT>(unit_name, cfg, std::move(input) )
			, input_cfg_(cfg)
			, input_frame_rescaled_0_( {.frame = Frame<SampleT>(output_cfg), .ts=TS() } )
			, input_frame_rescaled_1_( {.frame = Frame<SampleT>(output_cfg), .ts=TS() } )
			, input_ts_step_(TS(1, 0) / cfg.sample_rate)
			, input_ts_current_(ts_sync)
			, writer_(output_cfg, file_path, output_ts_start, codec_revision)
		{
			for(std::size_t ch = 0; ch < input_frame_rescaled_1_.frame.channels_per_frame; ++ch)
			{
				input_frame_rescaled_1_.frame.sample(ch) = fallback_sample;
			}
		}

	private:
		void pushNextFrame(const Frame<SampleT>& frame, const TS& ts)
		{
			input_frame_rescaled_0_.frame.samples = input_frame_rescaled_1_.frame.samples;
			input_frame_rescaled_0_.ts = input_frame_rescaled_1_.ts;

			input_frame_rescaled_1_.ts = ts;

			if(input_frame_rescaled_1_.frame.channels_per_frame == frame.channels_per_frame)
			{
				input_frame_rescaled_1_.frame.samples = frame.samples;
			}
			else
			{
				double sample_sum_t = .0;
				for(std::size_t ch = 0; ch < frame.channels_per_frame; ++ch)
				{
					sample_sum_t += static_cast<double>(frame.sample(ch) );
				}
				SampleT sample_t = static_cast<SampleT>(sample_sum_t / frame.channels_per_frame + 0.5);

				for(std::size_t ch = 0; ch < input_frame_rescaled_1_.frame.channels_per_frame; ++ch)
				{
					input_frame_rescaled_1_.frame.sample(ch) = sample_t;
				}
			}

			writer_.processNewWindow(input_frame_rescaled_0_, input_frame_rescaled_1_);
		}

	protected:
		void sinkProcedure() noexcept override
		{
			for(size_t frame = 0; frame < input_cfg_.block_size; ++frame)
			{
				Frame<SampleT> frame_buffer(input_cfg_);
				Sink<SampleT>::block_buffer_.copyOut(frame_buffer, frame);

				pushNextFrame(frame_buffer, input_ts_current_);

				input_ts_current_ += input_ts_step_;
			}
		}

	};

}
