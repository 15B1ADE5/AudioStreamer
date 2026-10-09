#include <core/Audio.h>
#include <core/CircularBuffer.h>
#include <backends/Dummy.h>
#include <units/DummyDSP.h>
#include <units/MyMixer.h>

#include <memory>

#include <unistd.h>
#include <vector>

using namespace audio;

int main()
{
	Config cfg { .channels_per_frame = 4, .buffer_size=256 };

	auto buf = std::make_shared<CircularBuffer<s32>>(cfg);
	auto buf_in = std::make_unique<CircularBufferIn<s32>>(buf);
	auto buf_out = std::make_unique<CircularBufferOut<s32>>(buf);

	auto buf3 = std::make_shared<CircularBuffer<s32>>(cfg);
	auto buf3_in = std::make_unique<CircularBufferIn<s32>>(buf3);
	auto buf3_out = std::make_unique<CircularBufferOut<s32>>(buf3);

	auto buf2 = std::make_shared<CircularBuffer<s32>>(cfg);
	auto buf2_in = std::make_unique<CircularBufferIn<s32>>(buf2);
	auto buf2_out = std::make_unique<CircularBufferOut<s32>>(buf2);

	
	DummySource<s32> src("DummySource_1", cfg, std::move(buf_in) );
	DummySource<s32> src2("DummySource_2", cfg, std::move(buf3_in) );

	std::vector<std::unique_ptr<CircularBufferOut<s32>>> dsp_inputs;
	dsp_inputs.emplace_back(std::move(buf_out) );
	dsp_inputs.emplace_back(std::move(buf3_out) );

	std::vector<std::unique_ptr<CircularBufferIn<s32>>> dsp_outputs;
	dsp_outputs.emplace_back(std::move(buf2_in) );
	
	//DummyDSP<s32> dsp("DummyDSP", cfg, dsp_inputs, dsp_outputs);
	MyMixer<s32> dsp("MyMixer", cfg, dsp_inputs, dsp_outputs);

	DummySink<s32> sink("DummySink", cfg, std::move(buf2_out) );


	sink.start();
	dsp.start();
	src.start();
	src2.start();

	usleep(1'000);
	src.stopSource();
	src2.stopSource();

	sink.join_thread();
	dsp.join_thread();
	src.join_thread();
	src2.join_thread();

	
	usleep(1'000'000);


	sink.start();
	dsp.start();
	src.start();
	src2.start();

	usleep(1'000);

	dsp.setInputGain(0, 300);

	usleep(100);

	src.stopSource();
	src2.stopSource();

	sink.join_thread();
	dsp.join_thread();
	src.join_thread();
	src2.join_thread();

	return 0;
}
