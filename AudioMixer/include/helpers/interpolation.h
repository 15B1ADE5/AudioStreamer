#pragma once

#include <core/Audio.h>
#include <helpers/TS.h>


namespace audio
{
	enum InterpolationType
	{
		Nearest,
		Linear
	};

	//-------------------------------------------------------------------------------------------------
	// Nearest interpolation
	template<typename SampleT>
	inline SampleT interplolateNearest(const SampleT s0, const SampleT s1, const TS interval, const TS ts)
	{
		return (ts < interval / 2) ? s0 : s1;
	}

	template<typename SampleT>
	inline SampleT interplolateNearest(const SampleT s0, const TS s0_ts, const SampleT s1, const TS s1_ts, const TS ts)
	{
		return interplolateNearest<SampleT>(s0, s1, s1_ts - s0_ts, ts - s0_ts);
	}

	//-------------------------------------------------------------------------------------------------
	// Linear interpolation
	template<typename SampleT>
	inline SampleT interplolateLinear(const SampleT s0, const SampleT s1, const TS interval, const TS ts)
	{
		return s0 + (s1 - s0) / interval.toDouble() * ts.toDouble();
	}

	template<typename SampleT>
	inline SampleT interplolateLinear(const SampleT s0, const TS s0_ts, const SampleT s1, const TS s1_ts, const TS ts)
	{
		return interplolateLinear<SampleT>(s0, s1, s1_ts - s0_ts, ts - s0_ts);
	}

}
