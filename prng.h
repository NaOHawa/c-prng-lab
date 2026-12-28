#ifndef PRNG_H
#define PRNG_H

#include <stdint.h>

/* 用结构体保存生成器的状态，避免每次调用都从同一个种子重新开始。 */
typedef struct {
    uint32_t state;
} Prng;

/* 初始化；seed 可以为 0。 */
void prng_init(Prng *rng, uint32_t seed);

/* 更新状态并返回一个原始的 32 位伪随机整数。 */
uint32_t prng_next(Prng *rng);

/* 生成闭区间 [min, max] 内的整数。
   调用者须保证 -1000000 <= min <= max <= 1000000。 */
int prng_generate(Prng *rng, int min, int max);

#endif
