#pragma once

/**
 * @file interpolation.h
 * @brief Nearest-sample and linear interpolation helpers.
 *
 * The functions interpolate SampleT values either from a relative interval/offset pair or from
 * two timestamped samples. They expect valid, ordered timestamps and a non-zero interval.
 */

#include <core/Audio.h>
#include <helpers/TS.h>


namespace audio
{
	/** @brief Selects an interpolation strategy. */
	enum InterpolationType
	{
		Nearest, /**< Select the nearer of two neighboring samples. */
		Linear   /**< Linearly interpolate between two neighboring samples. */
	};

	//-------------------------------------------------------------------------------------------------
	// Nearest interpolation
	/**
	 * @brief Choose the nearer of two samples using a relative interval and offset.
	 * @param s0 Sample at the start of the interval.
	 * @param s1 Sample at the end of the interval.
	 * @param interval Distance between the sample times.
	 * @param ts Offset from the first sample time.
	 * @return s0 for offsets before half the interval; otherwise s1.
	 */
	template<typename SampleT>
	inline SampleT interplolateNearest(const SampleT s0, const SampleT s1, const TS interval, const TS ts)
	{
		return (ts < interval / 2) ? s0 : s1;
	}

	/** @brief Nearest-sample interpolation using absolute timestamps. */
	template<typename SampleT>
	inline SampleT interplolateNearest(const SampleT s0, const TS s0_ts, const SampleT s1, const TS s1_ts, const TS ts)
	{
		return interplolateNearest<SampleT>(s0, s1, s1_ts - s0_ts, ts - s0_ts);
	}

	//-------------------------------------------------------------------------------------------------
	// Linear interpolation
	/**
	 * @brief Linearly interpolate between two samples using a relative interval and offset.
	 * @param s0 Sample at the start of the interval.
	 * @param s1 Sample at the end of the interval.
	 * @param interval Distance between sample times; must be non-zero.
	 * @param ts Offset from the first sample time.
	 * @return Interpolated sample converted to SampleT. Values outside the interval extrapolate.
	 */
	template<typename SampleT>
	inline SampleT interplolateLinear(const SampleT s0, const SampleT s1, const TS interval, const TS ts)
	{
		return s0 + (s1 - s0) / interval.toDouble() * ts.toDouble();
	}

	/** @brief Linear interpolation using absolute timestamps for the two samples and query time. */
	template<typename SampleT>
	inline SampleT interplolateLinear(const SampleT s0, const TS s0_ts, const SampleT s1, const TS s1_ts, const TS ts)
	{
		return interplolateLinear<SampleT>(s0, s1, s1_ts - s0_ts, ts - s0_ts);
	}

}
