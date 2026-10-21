#pragma once

/**
 * @file TS.h
 * @brief Timestamp representation and arithmetic helpers.
 *
 * TS represents a non-negative time value as seconds and microseconds. The type is used by the
 * TSCodec backend and interpolation helpers. Arithmetic is currently implemented directly on
 * the two unsigned fields; callers should keep values normalized and avoid underflow/overflow.
 */

#include <cstdint>
#include <string>
#include <format>
#include <chrono>

namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// TS - timestamp
	#pragma pack(push, 1)
	/**
	 * @brief Non-negative timestamp represented by seconds and microseconds.
	 *
	 * The intended normalized representation has us in [0, 1'000'000). This type is packed for
	 * layout compatibility with data structures that serialize the two fields, but its arithmetic
	 * is not a general signed-duration implementation.
	 */
	struct TS
	{
	public:
		/** @brief Whole seconds. */
		std::uint32_t s = 0;
		/** @brief Fractional microseconds, normalized by align(). */
		std::uint32_t us = 0;

		/** @brief Carry excess whole microseconds into s. */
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

		/** @brief Construct the zero timestamp. */
		inline constexpr TS()
		{}
		
		/** @brief Construct a timestamp and normalize the microsecond field. */
		inline constexpr TS(const std::uint32_t s, const std::int32_t us = 0)
			: s(s), us(us)
		{
			align();
		}

		/** @brief Copy a timestamp. */
		inline constexpr TS(const TS& other)
			: s(other.s), us(other.us)
		{}

		// Converters
		/** @brief Convert to total microseconds. Note: the current 32-bit return type limits the range. */
		inline constexpr std::int32_t toUS() const
		{
			return s * 1'000'000LL + us;
		}

		/** @brief Convert to seconds as a double. */
		inline constexpr double toDouble() const
		{
			return (double)s + (double)us / 1'000'000.0;
		}

		/** @brief Construct from fractional seconds. */
		static inline constexpr TS fromDouble(const double s) noexcept
		{
			const std::uint32_t sec_tmp = static_cast<std::uint32_t>(s + 0.5);
			return TS(
				sec_tmp,
				static_cast<std::uint32_t>( (s - static_cast<double>(sec_tmp) ) * 1'000'000.0 + 0.5)
			);
		}

		/** @brief Convert to a system_clock time point. */
		inline std::chrono::system_clock::time_point toChrono() const noexcept
		{
			return std::chrono::system_clock::time_point{
				std::chrono::seconds{s} + std::chrono::microseconds{us}
			};
		}

		/** @brief Format this timestamp as a calendar date/time string. */
		inline std::string toStr() const
		{
			return std::format("{:%Y-%m-%dT%H:%M:%S}", this->toChrono() );
		}

		// Operators
		/** @brief Add another non-negative time value. */
		inline constexpr TS operator +(TS const& r) const noexcept
		{
			return TS(s + r.s, us + r.us);
		}

		/** @brief Subtract another timestamp-like value; caller must ensure no underflow. */
		inline constexpr TS operator -(TS const& r) const noexcept
		{
			TS out(s - r.s);
			if(r.us > us)
			{
				out.us = 1'000'000LL + us - r.us;
				--(out.s);
			}
			else
			{
				out.us = us - r.us;
			}
			return out;
		}

		/** @brief Multiply the time value by an integer factor. */
		inline constexpr TS operator *(std::uint32_t k) const noexcept
		{
			return TS(
				static_cast<uint32_t>(static_cast<double>(s) * static_cast<double>(k) + 0.5),
				static_cast<uint32_t>(static_cast<double>(us) * static_cast<double>(k) + 0.5)
			);
		}

		/** @brief Divide the time value by a non-zero integer factor. */
		inline constexpr TS operator /(std::uint32_t k) const noexcept
		{
			return TS::fromDouble(s / static_cast<double>(k) )
				+ TS(0, static_cast<uint32_t>(static_cast<double>(us) / static_cast<double>(k) + 0.5) );
		}

		/** @brief Compare both timestamp fields for equality. */
		inline constexpr bool operator ==(TS const& r) const noexcept
		{
			return (s == r.s) && (us == r.us);
		}
	
		/** @brief Compare both timestamp fields for inequality. */
		inline constexpr bool operator !=(TS const& r) const noexcept
		{
			return !(*this == r);
		}
	
		/** @brief Return whether this timestamp is later than r. */
		inline constexpr bool operator >(TS const& r) const noexcept
		{
			if( (s > r.s) || ( (s == r.s) && (us > r.us) ) )
			{
				return true;
			}
			return false;
		}
	
		/** @brief Return whether this timestamp is later than or equal to r. */
		inline constexpr bool operator >=(TS const& r) const noexcept
		{
			if( (s > r.s) || ( (s == r.s) && (us >= r.us) ) )
			{
				return true;
			}
			return false;
		}
	
		/** @brief Return whether this timestamp is earlier than r. */
		inline constexpr bool operator <(TS const& r) const noexcept
		{
			return r > *this;
		}
	
		/** @brief Return whether this timestamp is earlier than or equal to r. */
		inline constexpr bool operator <=(TS const& r) const noexcept
		{
			return r >= *this;
		}

		/** @brief Replace this timestamp with r. */
		inline constexpr TS& operator =(TS const& r) noexcept
		{
			s = r.s;
			us = r.us;
			return *this;
		}

		/** @brief Add r to this timestamp and normalize microseconds. */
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
