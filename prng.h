#ifndef PRNG_H
#define PRNG_H

int count;
int prng_generate(unsigned int seed, int min, int max);
/*int prng_number(unsigned int* seed, int* min, int* max);
unsigned int prng_seed(unsigned int*seed);
int prng_max(int *max);
int prng_min(int *min);*/
int output_FILE(unsigned int*seed,int count, int *min, int *max);
void help(void);

#endif
