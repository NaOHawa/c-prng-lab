/* Educational bugfix exercise. This is NOT the PRNG implementation.
 * Compile: cc -std=c11 -Wall -Wextra sample_stats.c -o sample_stats
 * Usage: ./sample_stats INTEGER [INTEGER ...]
 * Input domain: -1000000 to 1000000 inclusive.
 * Expected: exact count, min, max and mean (two decimal places).
 */
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

typedef struct {
    int count;
    long min;
    long max;
    long long sum;
} Stats;

static void add_sample(Stats *s, long value)
{
    if (value < s->min) s->min = value;
    if (value > s->max) s->max = value;
    s->sum += value;
    ++s->count;
}

static double mean(const Stats *s)
{
    return (double)s->sum / (double)s->count;
}

int main(int argc, char *argv[])
{
    Stats s = {0};
    if (argc < 2) {
        fprintf(stderr, "Usage: sample_stats INTEGER [INTEGER ...]\n");
        return 1;
    }
    for (int i = 1; i < argc; ++i) {
        char *end;
        errno = 0;
        long value = strtol(argv[i], &end, 10);
        if (errno != 0 || end == argv[i] || *end != '\0' ||
            value < -1000000L || value > 1000000L) {
            fprintf(stderr, "Invalid integer: %s\n", argv[i]);
            return 1;
        }
        add_sample(&s, value);
    }
    printf("count=%d min=%ld max=%ld mean=%.2f\n",
           s.count, s.min, s.max, mean(&s));
    return 0;
}
