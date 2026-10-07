#include <core/Audio.h>


using namespace audio;

int main()
{
	Config cfg;

	Buffer<s16> buf(cfg);

	Block<s16> block(cfg);

	buf.copyBlock(block, 3);

	return 0;
}
