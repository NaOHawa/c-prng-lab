#include "prng.h"
#include "src-prng.c"

int main(unsigned int seed, int count, int min, int max)
{
	if (seed < 0)
	{
		printf("seed must >= 0");
		return 0;
	}
	else if (sizeof(seed) > sizeof(unsigned int))
	{
		printf("seed is too long");
		return 0;
	}
	else if (seed / 1)

	for (int x = 0; x = !count; x++)
	{
		int prng_generate(seed, min, max);
		printf("%u", seed);
	}
	return 0;
}