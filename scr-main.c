#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <inttypes.h>
#include "prng.h"

#define MAX_COUNT UINT32_C(1000000)
#define RANGE_LIMIT 1000000

/* 把命令行配置集中保存，而不是在头文件定义全局变量。 */
typedef struct {
    uint32_t seed;
    uint32_t count;
    int min;
    int max;
    const char *output_path;
    int stats;
} Options;

enum {
    SEEN_SEED = 1u << 0,
    SEEN_COUNT = 1u << 1,
    SEEN_MIN = 1u << 2,
    SEEN_MAX = 1u << 3,
    SEEN_OUTPUT = 1u << 4,
    SEEN_STATS = 1u << 5
};

static void help(void)
{
    puts("Usage: prng --seed N --count N --min N --max N [--output FILE] [--stats]");
    puts("  --seed N       0..4294967295");
    puts("  --count N      1..1000000");
    puts("  --min N        -1000000..1000000");
    puts("  --max N        -1000000..1000000");
    puts("  --output FILE  Write to a text file (overwrite)");
    puts("  --stats        Print count, min, max and mean to stderr");
    puts("  --help         Show this help");
    puts("Educational PRNG; do not use for security.");
}

static int error(const char *message, const char *detail)
{
    if (detail != NULL)
        fprintf(stderr, "Error: %s: %s\n", message, detail);
    else
        fprintf(stderr, "Error: %s\n", message);
    return 0;
}

/* 先检查词法，再用标准库转换。拒绝空串、空白、小数和尾随字符。 */
static int decimal_digits(const char *text, int allow_sign)
{
    if (allow_sign && (*text == '-' || *text == '+'))
        ++text;
    if (*text == '\0')
        return 0;
    while (*text != '\0') {
        if (*text < '0' || *text > '9')
            return 0;
        ++text;
    }
    return 1;
}

static int parse_u32(const char *text, uint32_t lower, uint32_t upper,
                     uint32_t *out)
{
    char *end;
    uintmax_t value;

    if (!decimal_digits(text, 0))
        return 0;
    errno = 0;
    value = strtoumax(text, &end, 10);
    if (errno == ERANGE || *end != '\0' || value < lower || value > upper)
        return 0;

    /* 只有确认值在范围内，才转换并通过指针返回结果。 */
    *out = (uint32_t)value;
    return 1;
}

static int parse_endpoint(const char *text, int *out)
{
    char *end;
    intmax_t value;

    if (!decimal_digits(text, 1))
        return 0;
    errno = 0;
    value = strtoimax(text, &end, 10);
    if (errno == ERANGE || *end != '\0' ||
        value < -RANGE_LIMIT || value > RANGE_LIMIT)
        return 0;
    *out = (int)value;
    return 1;
}

/* argc 是参数个数，argv 是参数字符串数组。argv[0] 为程序名。
   使用位掩码记录哪些选项已经出现：& 检查、|= 标记。 */
static int parse_args(int argc, char *argv[], Options *opt)
{
    unsigned int seen = 0;
    const unsigned int required = SEEN_SEED | SEEN_COUNT | SEEN_MIN | SEEN_MAX;

    for (int i = 1; i < argc; ++i) {
        const char *name = argv[i];
        unsigned int flag;

        if (strcmp(name, "--seed") == 0)
            flag = SEEN_SEED;
        else if (strcmp(name, "--count") == 0)
            flag = SEEN_COUNT;
        else if (strcmp(name, "--min") == 0)
            flag = SEEN_MIN;
        else if (strcmp(name, "--max") == 0)
            flag = SEEN_MAX;
        else if (strcmp(name, "--output") == 0)
            flag = SEEN_OUTPUT;
        else if (strcmp(name, "--stats") == 0)
            flag = SEEN_STATS;
        else
            return error("unknown option", name);

        if (seen & flag)
            return error("duplicate option", name);
        seen |= flag;

        if (flag == SEEN_STATS) {
            opt->stats = 1;
            continue;
        }

        /* 此选项需要值；i+1 必须还是合法的数组下标。 */
        if (i + 1 >= argc)
            return error("missing value for", name);

        const char *value = argv[++i];
        switch (flag) {
        case SEEN_SEED:
            if (!parse_u32(value, 0, UINT32_MAX, &opt->seed))
                return error("invalid seed", value);
            break;
        case SEEN_COUNT:
            if (!parse_u32(value, 1, MAX_COUNT, &opt->count))
                return error("invalid count", value);
            break;
        case SEEN_MIN:
            if (!parse_endpoint(value, &opt->min))
                return error("invalid min", value);
            break;
        case SEEN_MAX:
            if (!parse_endpoint(value, &opt->max))
                return error("invalid max", value);
            break;
        case SEEN_OUTPUT:
            if (*value == '\0' || strncmp(value, "--", 2) == 0)
                return error("invalid output path", value);
            opt->output_path = value;
            break;
        default:
            return error("unexpected option", name);
        }
    }

    if ((seen & required) != required)
        return error("required options: --seed --count --min --max", NULL);
    if (opt->min > opt->max)
        return error("min must be <= max", NULL);
    return 1;
}

static int generate(const Options *opt)
{
    Prng rng;
    FILE *out = stdout;
    int actual_min = 0;
    int actual_max = 0;
    int64_t sum = 0; /* 最多 10^6 个绝对值不超过 10^6 的数，32 位有溢出风险。 */
    int ok = 1;

    prng_init(&rng, opt->seed);

    if (opt->output_path != NULL) {
        out = fopen(opt->output_path, "w");
        if (out == NULL)
            return error("cannot open output file", opt->output_path);
    }

    for (uint32_t i = 0; i < opt->count; ++i) {
        /* 调用函数，而不是在循环体内重新声明函数。 */
        int number = prng_generate(&rng, opt->min, opt->max);

        if (fprintf(out, "%d\n", number) < 0) {
            ok = error("cannot write output", opt->output_path);
            break;
        }

        if (opt->stats) {
            /* 用第一个实际值初始化，不以 0 作为最值的初始基准。 */
            if (i == 0 || number < actual_min)
                actual_min = number;
            if (i == 0 || number > actual_max)
                actual_max = number;
            sum += number;
        }
    }

    /* fclose 也可能在刷新缓冲区时失败；不要关闭 stdout。 */
    if (out != stdout) {
        if (fclose(out) == EOF)
            ok = error("cannot close output file", opt->output_path);
    } else if (fflush(out) == EOF) {
        ok = error("cannot flush stdout", NULL);
    }

    if (ok && opt->stats) {
        /* 先转成 double，避免整数除法丢失小数。 */
        double mean = (double)sum / opt->count;
        if (fprintf(stderr, "count=%" PRIu32 " min=%d max=%d mean=%.6f\n",
                    opt->count, actual_min, actual_max, mean) < 0 ||
            fflush(stderr) == EOF)
            return 0;
    }
    return ok;
}

int main(int argc, char *argv[])
{
    Options opt = {0};

    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        help();
        return fflush(stdout) == EOF ? EXIT_FAILURE : EXIT_SUCCESS;
    }

    if (!parse_args(argc, argv, &opt))
        return EXIT_FAILURE;

    return generate(&opt) ? EXIT_SUCCESS : EXIT_FAILURE;
}
