#include <stdio.h>
#include "prng.h"

int prng_generate(unsigned int seed, int min, int max)
{
	seed ^= seed << 13;
	seed ^= seed >> 17;
	seed ^= seed << 5;
	int x = max - min + 1;
	seed = seed / x + min;
	return seed;
}

