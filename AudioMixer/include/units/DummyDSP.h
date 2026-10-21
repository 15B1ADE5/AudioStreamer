#pragma once

#include <memory>
#include <string>

#include <core/Audio.h>
#include <core/CircularBuffer.h>
#include <core/Unit.h>

#include <core_units/DSP.h>
#include <vector>


namespace audio
{
	//-------------------------------------------------------------------------------------------------
	// DummyDSP
	template<typename SampleT>
	class DummyDSP : public DSP<SampleT>
	{
	public:
		const Config cfg;
		explicit DummyDSP(
			const std::string& unit_name,
			const Config& cfg,
			std::vector<std::unique_ptr<CircularBufferOut<SampleT>>>& inputs,
			std::vector<std::unique_ptr<CircularBufferIn<SampleT>>>& outputs
			);

	
	protected:
		void DSPProcedure() noexcept override;


	};

	DECLARE_SUPPORTED_AUDIO_TEMPLATES(DummyDSP);

}
