# v0.1 完成版：C 语言复习说明

由小龙娘根据 NaOH 的初版代码（PR #5，提交 8e67586）补齐需求，保留原有 Xorshift32 算法思路及三个文件的命名。仅用于学习，不是密码学随机数生成器。

## 1. 文件职责与构建

- `prng.h`：声明结构体、核心函数接口；使用头文件保护。
- `src-prng.c`：初始化、更新种子状态、生成指定区间整数，不负责输入输出。
- `scr-main.c`：命令行解析、输入检查、文件输出、统计。
- `test_cli.py`：可选的自动验收测试，程序本身不依赖 Python。

Linux / GCC 或 Clang：

```sh
cc -std=c11 -Wall -Wextra -Wpedantic scr-main.c src-prng.c -o prng
./prng --seed 42 --count 10 --min 1 --max 6 --stats
```

Windows Visual Studio Developer Command Prompt（支持 C11 的 MSVC）：

```bat
cl /nologo /std:c11 /W4 /utf-8 scr-main.c src-prng.c /Fe:prng.exe
prng.exe --seed 42 --count 10 --min 1 --max 6 --stats
```

两个 .c 文件都要参加编译，不要在其中一个 .c 文件里 include 另一个 .c 文件。

## 2. 按这个顺序阅读源码

| 知识点 | 对应函数或代码 | 复习重点 |
|---|---|---|
| 多文件编程 | prng.h | 声明与定义、头文件保护、链接 |
| 结构体、指针 | Prng、prng_init、prng_next | 指针传递与 `->` 修改状态 |
| 位运算 | prng_next | 异或、左右移位、无符号整型 |
| 整数与运算 | prng_generate | 余数、区间长度、类型转换 |
| 主函数参数 | main、parse_args | argc、argv、字符串数组、strcmp |
| 选项检查 | SEEN_* | 与运算检查标志、或运算设置标志、switch |
| 输入验证 | decimal_digits、parse_u32、parse_endpoint | 字符串转换、errno、指针输出参数、溢出 |
| 文件和循环 | generate | fopen、fprintf、fclose、fflush、退出码 |
| 统计及类型 | generate | 首值初始化、64 位求和、浮点除法 |

## 3. 原版中值得复习的问题

1. 标准 C 的命令行主函数使用 `int main(int argc, char *argv[])`，用户输入的数字先以字符串进入程序，再转换。
2. `seed < 0` 对无符号变量恒为假；`sizeof(seed)` 是类型的字节数，不是用户输入数字的大小。应在转换之前检查文本和允许范围。
3. `x = !count` 是赋值和逻辑非，不是小于比较；应根据生成个数确定循环次数。
4. `int prng_generate(seed, min, max);` 并不是有效的函数调用；用返回值保存生成结果。
5. 除法不会保证结果落在目标区间。余数才在 `0..width-1` 内，再加下界。此版额外用拒绝采样减少取模偏差，不需要先掌握概率论才能读懂主体。
6. 值传递不会修改调用者的种子；把生成器状态放入结构体，通过指针更新状态。
7. Xorshift32 的全零状态是固定点。这里规定种子 0 映射到固定非零常数 0x6D2B79F5，因而这两个种子序列相同；同一实现的种子可复现，不承诺任意不同种子产生不同序列。
8. 统计求和最大可达 10^12，所以使用 int64_t；先将和转换为 double，再做除法。

## 4. 运行示例与本地检查

```sh
./prng --seed 42 --count 10 --min 1 --max 6
./prng --seed 0 --count 5 --min -3 --max -3
./prng --seed 42 --count 100 --min -10 --max 10 --output result.txt --stats
./prng --seed 0 --count 5abc --min -3 --max -3
python3 test_cli.py ./prng
```

实测（Linux GCC 14.2.0，C11）：

- 严格编译（-Wall -Wextra -Wpedantic -Wconversion -Werror）通过，没有警告。
- 正常生成、同种子复现、种子 42/43 区分、种子 0 单点负区间通过。
- 文件覆盖及统计与文件内容一致；非法参数、重复选项、文件打开与写入异常正确拒绝。
- 100 万个数的上下界及输出数量验证通过。
- 使用 GCC UndefinedBehaviorSanitizer 重新构建并运行同一套测试，也通过。
- 60000 个 1～6 样本频数：9986、9878、10077、10065、10009、9985。频数接近只是粗略检查，不证明独立性或随机性。
- 未在 Windows/MSVC 实机运行；上面的 MSVC 命令供自行验证。

不必背诵整份项目。复习时先看核心状态、argc/argv 和文件输出三个模块，然后再读参数校验和统计。
