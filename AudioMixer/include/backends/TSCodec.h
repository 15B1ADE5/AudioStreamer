#pragma once

#include <core_units/Source.h>
#include <core_units/Sink.h>

#include <cstdint>
#include <string>
#include <format>
#include <chrono>
#include <stdexcept>
#include <vector>
#include <fstream>

namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// TS - timestamp
	#pragma pack(push, 1)
	struct TS
	{
	public:
		uint32_t s = 0;
		uint32_t us = 0;

		inline constexpr void align() noexcept
		{
			if(us)
			{
				if(us >= 1'000'000LL)
				{
					s += us / 1'000'000LL;
					us = us % 1'000'000LL;
				}
			}
		}

		inline constexpr TS()
		{}
		
		inline constexpr TS(const uint32_t s, const int32_t us = 0)
			: s(s), us(us)
		{
			align();
		}

		inline constexpr TS(const TS& other)
			: s(other.s), us(other.us)
		{}

		// Converters
		inline constexpr int32_t toUS() const
		{
			return s * 1'000'000LL + us;
		}

		inline constexpr double toDouble() const
		{
			return (double)s + (double)us / 1'000'000.0;
		}

		static inline constexpr TS fromDouble(const double s) noexcept
		{
			const uint32_t sec_tmp = static_cast<uint32_t>(s);
			return TS(
				sec_tmp,
				static_cast<uint32_t>( (s - static_cast<double>(sec_tmp) ) * 1'000'000.0)
			);
		}

		inline std::chrono::system_clock::time_point toChrono() const noexcept
		{
			return std::chrono::system_clock::time_point{
				std::chrono::seconds{s} + std::chrono::microseconds{us}
			};
		}

		inline std::string toStr() const // format is "%Y-%m-%dT%H:%M:%S:%US"
		{
			return std::format("{:%Y-%m-%dT%H:%M:%S}", this->toChrono() );
		}

		// Operators
		inline constexpr TS operator +(TS const& r) const noexcept
		{
			return TS(s + r.s, us + r.us);
		}

		inline constexpr TS operator *(uint32_t k) const noexcept
		{
			return TS(s * static_cast<int32_t>(k), 0) + TS(0, us * static_cast<int32_t>(k) );
		}

		inline constexpr TS operator /(uint32_t k) const noexcept
		{
			return TS::fromDouble(s / static_cast<double>(k) ) + TS(0, us / static_cast<uint32_t>(k));
		}

		inline constexpr bool operator ==(TS const& r) const noexcept
		{
			return (s == r.s) && (us == r.us);
		}
	
		inline constexpr bool operator !=(TS const& r) const noexcept
		{
			return !(*this == r);
		}
	
		inline constexpr bool operator >(TS const& r) const noexcept
		{
			if( (s > r.s) || ( (s == r.s) && (us > r.us) ) )
			{
				return true;
			}
			return false;
		}
	
		inline constexpr bool operator >=(TS const& r) const noexcept
		{
			if( (s > r.s) || ( (s == r.s) && (us >= r.us) ) )
			{
				return true;
			}
			return false;
		}
	
		inline constexpr bool operator <(TS const& r) const noexcept
		{
			return r > *this;
		}
	
		inline constexpr bool operator <=(TS const& r) const noexcept
		{
			return r >= *this;
		}

		inline constexpr TS& operator =(TS const& r) noexcept
		{
			s = r.s;
			us = r.us;
			return *this;
		}

		inline constexpr TS& operator +=(TS const& r) noexcept
		{
			s += r.s;
			us += r.us;
			align();
			return *this;
		}

	};
	#pragma pack(pop)

	//-------------------------------------------------------------------------------------------------
	// File
	class File
	{
	protected:
		std::fstream file_;

	public:
		~File()
		{
			if (!file_.is_open())
			{
				return;
			}

			// Clear previous EOF/fail state before checking close().
			file_.clear();
			file_.close();

			if (file_.fail())
			{
				throw std::runtime_error("Failed to close file");
			}
		}
	};

	class ReadFile : public File
	{
	public:
		ReadFile(const std::string& path)
		{
			if(file_.is_open())
			{
				throw std::logic_error("File is already open");
			}
	
			file_.open(path, std::ios::in | std::ios::binary);
	
			if(!file_.is_open() || !file_)
			{
				throw std::runtime_error(
					"Failed to open file: " + path
				);
			}
		}

		std::vector<std::uint8_t> read(std::size_t bytes)
		{
			if(bytes == 0)
			{
				return {};
			}
	
			if(bytes > static_cast<std::size_t>(std::numeric_limits<std::streamsize>::max()))
			{
				throw std::runtime_error("Read size exceeds streamsize limit");
			}
	
			std::vector<std::uint8_t> data(bytes);
	
			file_.read(
				reinterpret_cast<char*>(data.data() ),
				static_cast<std::streamsize>(bytes)
			);
	
			if(file_.gcount() != static_cast<std::streamsize>(bytes))
			{
				throw std::runtime_error("Failed to read requested number of bytes");
			}
	
			return data;
		}

	};

	class WriteFile : public File
	{
	public:
		WriteFile(const std::string& path)
		{
			if(file_.is_open())
			{
				throw std::logic_error("File is already open");
			}
	
			file_.open(path, std::ios::out | std::ios::binary | std::ios::trunc);
	
			if(!file_.is_open() || !file_)
			{
				throw std::runtime_error(
					"Failed to open file: " + path
				);
			}
		}

		void write(std::vector<std::uint8_t> data)
		{
			if(data.empty())
			{
				return;
			}
	
			if(data.size() > static_cast<std::size_t>(std::numeric_limits<std::streamsize>::max() ) )
			{
				throw std::runtime_error("Write size exceeds streamsize limit");
			}
	
			file_.write(
				reinterpret_cast<const char*>(data.data() ),
				static_cast<std::streamsize>(data.size() )
			);
	
			if(!file_)
			{
				throw std::runtime_error("Failed to write data");
			}
		}
	};
	
	//-------------------------------------------------------------------------------------------------
	// TSCodec
	inline static constexpr char tscodec_header_magic_v1[] = "ts-codec";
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

		WriteFile file_;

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
		{}

	protected:
		void sourceProcedure() noexcept override
		{
			for(size_t frame = 0; frame < Source<SampleT>::block_buffer_.block_size; ++frame)
			{
				for(size_t ch = 0; ch < Source<SampleT>::block_buffer_.channels_per_frame; ++ch)
				{
					Source<SampleT>::block_buffer_.sample(frame, ch) = ch;
				}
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
				.block_size = data.size()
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
				tscodec_header_magic_v1,
				tscodec_header_magic_v1 + sizeof(tscodec_header_magic_v1)
			) );

			// header
			TSCodecHeader header {
				.sample_rate = target_cfg_.sample_rate,
				.sample_size = static_cast<std::uint32_t>(target_cfg_.sample_type)
			};
			std::vector<std::uint8_t> data(sizeof(header) );
			std::memcpy(data.data(), &header, sizeof(header) );
			file_.write(data);
		}

	};

}
