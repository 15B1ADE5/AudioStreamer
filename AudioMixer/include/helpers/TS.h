#pragma once

#include <cstdint>
#include <string>
#include <format>
#include <chrono>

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

}
