#include <core/Audio.h>
#include <core/CircularBuffer.h>
#include <backends/Dummy.h>
#include <units/DummyDSP.h>

#include <memory>

#include <unistd.h>

using namespace audio;

int main()
{
	Config cfg { .channels_per_frame = 4, .buffer_size=256 };

	auto buf = std::make_shared<CircularBuffer<s32>>(cfg);
	auto buf_in = std::make_unique<CircularBufferIn<s32>>(buf);
	auto buf_out = std::make_unique<CircularBufferOut<s32>>(buf);

	auto buf2 = std::make_shared<CircularBuffer<s32>>(cfg);
	auto buf2_in = std::make_unique<CircularBufferIn<s32>>(buf2);
	auto buf2_out = std::make_unique<CircularBufferOut<s32>>(buf2);

	
	DummySource<s32> src("DummySource", cfg, std::move(buf_in) );

	DummyDSP<s32> dsp(cfg, std::move(buf_out), std::move(buf2_in) );

	DummySink<s32> sink("DummySink", cfg, std::move(buf2_out) );


	sink.start();
	dsp.start();
	src.start();

	usleep(1'000'000);
	src.stopSource();

	sink.join_thread();
	dsp.join_thread();
	src.join_thread();

	
	usleep(1'000'000);


	sink.start();
	dsp.start();
	src.start();

	usleep(1'000'000);
	src.stopSource();

	sink.join_thread();
	dsp.join_thread();
	src.join_thread();

	return 0;
}
