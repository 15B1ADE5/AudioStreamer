#include <core/Audio.h>
#include <core/CircularBuffer.h>

using namespace audio;

int main()
{
	Config cfg;

	CircularBuffer<s32> buf(cfg);

	Block<s32> block(cfg);

	buf.write(block);
	buf.read(block);

	
	return 0;
}
