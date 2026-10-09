#include <core/Audio.h>
#include <core/CircularBuffer.h>
#include <backends/Dummy.h>
#include <cstddef>
#include <units/DummyDSP.h>
#include <units/MyMixer.h>

#include <memory>

#include <unistd.h>
#include <vector>

using namespace audio;


class MixerExample
{
private:
	Config cfg{ .channels_per_frame = 4, .buffer_size=256 };

	std::unique_ptr<DummySource<s32>> src0;
	std::unique_ptr<DummySource<s32>> src1;
	std::unique_ptr<DummySource<s32>> src2;

	std::unique_ptr<MyMixer<s32>> dsp;

	std::unique_ptr<DummySink<s32>> dst;

public:
	MixerExample()
	{
		// Pipes
		auto pipe_src0_dsp = std::make_shared<CircularBuffer<s32>>(cfg);
		auto pipe_src0_dsp_in = std::make_unique<CircularBufferIn<s32>>(pipe_src0_dsp);
		auto pipe_src0_dsp_out = std::make_unique<CircularBufferOut<s32>>(pipe_src0_dsp);

		auto pipe_src1_dsp = std::make_shared<CircularBuffer<s32>>(cfg);
		auto pipe_src1_dsp_in = std::make_unique<CircularBufferIn<s32>>(pipe_src1_dsp);
		auto pipe_src1_dsp_out = std::make_unique<CircularBufferOut<s32>>(pipe_src1_dsp);

		auto pipe_src2_dsp = std::make_shared<CircularBuffer<s32>>(cfg);
		auto pipe_src2_dsp_in = std::make_unique<CircularBufferIn<s32>>(pipe_src2_dsp);
		auto pipe_src2_dsp_out = std::make_unique<CircularBufferOut<s32>>(pipe_src2_dsp);

		auto pipe_dsp_dst = std::make_shared<CircularBuffer<s32>>(cfg);
		auto pipe_dsp_dst_in = std::make_unique<CircularBufferIn<s32>>(pipe_dsp_dst);
		auto pipe_dsp_dst_out = std::make_unique<CircularBufferOut<s32>>(pipe_dsp_dst);

		// Sources
		src0 = std::make_unique<DummySource<s32>>("Source_0", cfg, std::move(pipe_src0_dsp_in) );
		src1 = std::make_unique<DummySource<s32>>("Source_1", cfg, std::move(pipe_src1_dsp_in) );
		src2 = std::make_unique<DummySource<s32>>("Source_2", cfg, std::move(pipe_src2_dsp_in) );

		// DSP
		std::vector<std::unique_ptr<CircularBufferOut<s32>>> dsp_inputs;
		dsp_inputs.emplace_back(std::move(pipe_src0_dsp_out) );
		dsp_inputs.emplace_back(std::move(pipe_src1_dsp_out) );
		dsp_inputs.emplace_back(std::move(pipe_src2_dsp_out) );

		std::vector<std::unique_ptr<CircularBufferIn<s32>>> dsp_outputs;
		dsp_outputs.emplace_back(std::move(pipe_dsp_dst_in) );

		dsp = std::make_unique<MyMixer<s32>>("MyDSP", cfg, dsp_inputs, dsp_outputs);

		// Output Sink
		dst = std::make_unique<DummySink<s32>>("Sink", cfg, std::move(pipe_dsp_dst_out) );
	}

	void start()
	{
		src0->start();
		src1->start();
		src2->start();
		dsp->start();
		dst->start();
	}

	void stop()
	{
		src0->stopSource();
		src1->stopSource();
		src2->stopSource();
	
		dst->join_thread();
		dsp->join_thread();
		src0->join_thread();
		src1->join_thread();
		src2->join_thread();
	}

	size_t inputCount()
	{
		return dsp->inputsCount();
	}

	size_t outputCount()
	{
		return dsp->outputsCount();
	}

	float getInputGain(size_t index)
	{
		return dsp->getInputGain(index);
	}

	float getOutputGain(size_t index)
	{
		return dsp->getOutputGain(index);
	}

	void setInputGain(size_t index, float gain)
	{
		return dsp->setInputGain(index, gain);
	}

	void setOutputGain(size_t index, float gain)
	{
		return dsp->setOutputGain(index, gain);
	}
};




int main()
{
	MixerExample mixer;

	mixer.start();

	usleep(1'000);
	mixer.stop();
	
	usleep(1'000'000);
	mixer.start();

	usleep(1'000);
	mixer.stop();

	return 0;
}
