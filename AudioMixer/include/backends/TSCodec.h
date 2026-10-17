#pragma once

#include <core/Audio.h>
#include <core_units/Source.h>
#include <core_units/Sink.h>
#include <helpers/TS.h>
#include <helpers/File.h>

#include <stdio.h>

#include <cstdint>
#include <algorithm>
#include <cstring>
#include <iterator>
#include <string>
#include <stdexcept>
#include <sys/types.h>
#include <vector>

namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// Sample interpolation
	template<typename SampleT>
	struct SampleTS
	{
		SampleT sample;
		TS ts;
	};

	template<typename SampleT>
	SampleT interplolate(const SampleT s0, const SampleT s1, const TS interval, const TS ts)
	{
		
		return s0 + (s1 - s0) / interval.toDouble() * ts.toDouble();
	}

	template<typename SampleT>
	SampleT interplolate(const SampleTS<SampleT> s0, const SampleTS<SampleT> s1, const TS ts)
	{
		return interplolate<SampleT>(s0.sample, s1.sample, s1.ts - s0.ts, ts - s0.ts);
	}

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


	//-------------------------------------------------------------------------------------------------
	// TSCodecSource
	template<typename SampleT>
	class TSCodecSource : public Source<SampleT>
	{
		// Settings
		const Config output_cfg_;
		const SampleT output_fallback_sample_;
		ReadFile input_file_;
		Config input_cfg_;
		std::size_t input_frame_size_;

		// Input data
		std::vector<std::uint8_t> input_header_buffer_ = std::vector<std::uint8_t>(sizeof(TSCodecBlockHeader) );
		std::vector<std::uint8_t> input_data_buffer_;
		std::size_t input_data_buffer_byte_ = 0;
		bool input_data_end_ = false;
		bool input_data_last_frame_end_ = false;
		Frame<SampleT> input_frame_buf_ = Frame<SampleT>(0);


		// Buffered data
		struct FrameTS
		{
			Frame<SampleT> frame;
			TS ts;
		};
		FrameTS buffered_frame_0;
		FrameTS buffered_frame_1;
		
		// Output data
		Frame<SampleT> output_frame_buf_;
		bool output_last_block_written_ = false;

		// Time sync
		TS input_ts_step_;
		TS input_ts_current_;
		
		const TS output_ts_step_;
		TS output_ts_current_;

	public:
		explicit TSCodecSource(
			const std::string& unit_name,
			const Config& cfg,
			std::unique_ptr<CircularBufferIn<SampleT>> output,
			const std::string& file_path,
			const TS ts_start,
			const SampleT fallback_sample = 0x0
		)
			: Source<SampleT>(unit_name, cfg, std::move(output) )
			, output_cfg_(cfg)
			, output_fallback_sample_(fallback_sample)
			, input_file_(file_path)
			, buffered_frame_0( {.frame = Frame<SampleT>(cfg), .ts=TS() } )
			, buffered_frame_1( {.frame = Frame<SampleT>(cfg), .ts=TS() } )
			, output_frame_buf_(cfg)
			, output_ts_step_(TS(1, 0) / cfg.sample_rate)
			, output_ts_current_(ts_start)
		{
			for(std::size_t ch = 0; ch < output_frame_buf_.channels_per_frame; ++ch)
			{
				output_frame_buf_.sample(ch) = output_fallback_sample_;
			}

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
				throw std::runtime_error("TSCodecSource: HeaderError: Failed to read");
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
				throw std::runtime_error("TSCodecSource: HeaderError: Invalid/Unsupported sample size");
			}

			input_cfg_ = Config(
				static_cast<std::size_t>(sample_rate),
				static_cast<std::size_t>(sample_size) / 8,
				channels ? static_cast<std::size_t>(channels) : 1
			);

			input_frame_size_ = input_cfg_.channels_per_frame * input_cfg_.sample_size;

			input_frame_buf_ = Frame<SampleT>(input_cfg_.channels_per_frame);

			input_ts_step_ = TS(1, 0) / input_cfg_.sample_rate;

			printf("\n[Header]\n");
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
				auto data_magic_tail = input_file_.readAndCheckError(sizeof(tscodec_header_magic) - sizeof(tscodec_header_magic_v2) );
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
			printf("-- readNextBlockHeader()\n");
			
			auto res = input_file_.read(input_header_buffer_, sizeof(TSCodecBlockHeader) );
			printf("-- readNextBlockHeader() : input_header_buffer_.size() = %zu\n", input_header_buffer_.size() );

			printf("-- readNextBlockHeader() : res = %zi\n", res);
			if( (res < 0) || (static_cast<std::size_t>(res) != sizeof(TSCodecBlockHeader) ) )
			{
				printf("readNextBlockHeader() = false\n");
				return false;
			}
			
			TSCodecBlockHeader header;
			std::memcpy(&header, input_header_buffer_.data(), sizeof(TSCodecBlockHeader) );
			printf("-- readNextBlockHeader() : header.block_size = %u\n", header.block_size);

			if(header.block_size < sizeof(TSCodecBlockHeader) )
			{
				printf("Error: in some block header read: block_size is smaller than block header size");
				printf("readNextBlockHeader() = false\n");
				return false;
			}

			block_payload_size = static_cast<std::size_t>(header.block_size) - sizeof(TSCodecBlockHeader);

			if(block_payload_size % input_frame_size_ != 0)
			{
				// ToDo: possible log error or Source termination
				printf("Warning: some block from source file is not aligned, ignoring last frame from that block");
			}

			input_ts_current_ = TS(header.time_s, header.time_us);
			printf("-- readNextBlockHeader() : input_ts_current_ = (%u, %u)\n", input_ts_current_.s, input_ts_current_.us);

			printf("readNextBlockHeader() = true\n");
			return true;
		}

		bool readNextBlock()
		{
			std::size_t data_size;
			if(!readNextBlockHeader(data_size) )
			{
				printf("readNextBlock() = false\n");
				return false;
			}
			
			input_data_buffer_.resize(data_size);

			auto res = input_file_.read(input_data_buffer_, data_size);
			if( (res < 0) || (static_cast<std::size_t>(res) != data_size) )
			{
				printf("readNextBlock() = false\n");
				return false;
			}

			printf("readNextBlock() = true\n");
			return true;
		}

		bool extractNextFrame()
		{
			if(input_data_end_)
			{
				printf("extractNextFrame() = false\n");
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
				printf("extractNextFrame() = false; input_data_end_ = true\n");
				return false;
			}
			printf("extractNextFrame() = true\n");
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
				printf("readAndRescaleNextFrame() = false\n");
				return true;
			}
			printf("readAndRescaleNextFrame() = true\n");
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

		bool acquireNextFrame(Frame<SampleT>& frame, const TS& ts)
		{
			printf("acquireNextFrame() : ts = (%u, %u)\n", ts.s, ts.us);
			printf("acquireNextFrame() : f0.ts = (%u, %u)\n", buffered_frame_0.ts.s, buffered_frame_0.ts.us);
			printf("acquireNextFrame() : f1.ts = (%u, %u)\n", buffered_frame_1.ts.s, buffered_frame_1.ts.us);
			while( (ts < buffered_frame_0.ts) || (ts > buffered_frame_1.ts) )
			{
				if(!loadNextFrameToBuffer() )
				{
					printf("exit\n---\n");
					return false;
				}
			}
			
			for(std::size_t ch = 0; ch < output_cfg_.channels_per_frame; ++ch)
			{
				frame.sample(ch) = interplolate<SampleT>(
					SampleTS<SampleT>{ .sample = buffered_frame_0.frame.sample(ch), .ts = buffered_frame_0.ts},
					SampleTS<SampleT>{ .sample = buffered_frame_1.frame.sample(ch), .ts = buffered_frame_1.ts},
					ts
				);
				printf("0x%04X, ", frame.sample(ch) );
			}
			printf("\n---\n");
			return true;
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
						input_data_last_frame_end_ |= !acquireNextFrame(output_frame_buf_, output_ts_current_);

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
				sizeOfSample(target_cfg_.sample_type) * target_cfg_.block_size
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
			file_.writeAndCheckError(data);
			ts_current_ += ts_block_increment_;
		}

		virtual void writeHeader()
		{
			// magic
			file_.writeAndCheckError(std::vector<std::uint8_t>(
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
			file_.writeAndCheckError(data);
		}

	};

}
