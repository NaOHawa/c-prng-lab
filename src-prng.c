#include "prng.h"

void prng_init(Prng *rng, uint32_t seed)
{
    /* Xorshift32 的 0 状态会永远保持为 0，所以给种子 0 一个固定非零状态。
       因此 seed=0 与这个特殊常量的序列相同；这是本教学实现的明确约定。 */
    rng->state = seed == 0 ? UINT32_C(0x6D2B79F5) : seed;
}

uint32_t prng_next(Prng *rng)
{
    uint32_t x = rng->state;

    /* 保留 NaOH 的三个异或移位步骤。使用无符号整数定义移位行为。 */
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;

    /* 通过指针写回结构体，下一次调用就从新状态继续递推。 */
    rng->state = x;
    return x;
}

int prng_generate(Prng *rng, int min, int max)
{
    uint32_t width = (uint32_t)(max - min + 1);

    /* Xorshift32 的非零状态均在 [1, UINT32_MAX]。
       减 1 后，原始样本范围为 [0, UINT32_MAX-1]。
       只接收长度能被 width 整除的一段，避免取模造成的额外偏差。 */
    uint32_t limit = UINT32_MAX - UINT32_MAX % width;
    uint32_t sample;

    do {
        sample = prng_next(rng) - UINT32_C(1);
    } while (sample >= limit);

    /* 余数在 [0, width-1]。先转为有符号整数，再加负数下界。 */
    return min + (int)(sample % width);
}
