#include <core/Audio.h>


using namespace audio;

int main()
{
	Config cfg;

	Buffer<s32> buf(cfg);

	Block<s32> block(cfg);

	buf.copyIn(block, 3);
	buf.copyOut(block, 3);

	
	return 0;
}
