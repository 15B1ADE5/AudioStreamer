#include <core/Audio.h>


using namespace audio;

int main()
{
	Config cfg;

	Buffer<s32> buf(cfg);

	Block<s32> block(cfg);

	buf.copyBlock(block, 3);

	return 0;
}
