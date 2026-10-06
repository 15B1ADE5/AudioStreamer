#pragma once

#include <cstdint>

namespace audio
{
	typedef std::int8_t s8; 
	typedef std::int16_t s16; 
	typedef std::int32_t s32; 
	
	enum class BitsPerSample : std::uint8_t
	{
		S8 = 8,
		S16 = 16,
		S32 = 32
	};

	enum class SamplingFrequency : std::uint32_t
	{
		Freq8kHz = 8000,
		Freq16kHz = 16000,
		Freq44_1kHz = 44100,
		Freq48kHz = 48000,
		Freq96kHz = 96000
	};
}

