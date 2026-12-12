# PractRand 统计质量验证工具

本目录提供 RandX 库所有引擎（7 统计 PRNG + 1 CSPRNG = 8 个）的 PractRand 统计质量自动化验证工具。

## 目录结构

```
tools/pract_rand/
├── gen_practrand_stream.cpp   引擎原始字节流生成器（C++）
├── run_practrand.py           测试驱动（Python3）
├── download_practrand.sh      PractRand 下载与构建脚本（Bash）
├── practrand.lock             上游仓库与版本锁定文件
├── tests/                     驱动单元测试与判定用例
│   ├── fixtures/              PractRand 判定文本样本
│   └── test_run_practrand.py  测试驱动状态机与优先级测试
└── README.md                  本文件
```

## 快速开始

### 1. 构建 PractRand（一次性）

```bash
cd tools/pract_rand
bash download_practrand.sh
# 产物：./PractRand_build/RNG_test
```

环境要求：g++、make、git。手动触发 PractRand 工作流时，CI 会完成构建。

### 2. 运行测试

```bash
# 命令行默认使用 nightly profile，全部 8 个引擎各测 4 GiB
conda run --no-capture-output python run_practrand.py

# 只测单个引擎
conda run --no-capture-output python run_practrand.py --engine sfc64

# 自定义测试长度（本地快速验证）
conda run --no-capture-output python run_practrand.py --length 512MB

# 失败仍继续（CI 调试用）
conda run --no-capture-output python run_practrand.py --keep-going
```

测试驱动会自动编译 `gen_practrand_stream.cpp`（若未编译），并按平台自动添加链接参数：
- Windows：`-lbcrypt`
- macOS：`-framework Security`
- Linux：无（getrandom 在 libc 内置）

## 测试长度说明

目标长度、检查点和超时统一由 [practrand_policy.json](practrand_policy.json) 管理。当前 quick 和 nightly 两种 profile 的八个引擎目标均为 4 GiB（`4294967296` 字节）；命令行默认使用 nightly，Actions 手动运行默认使用 quick。

| Profile | 全部引擎目标 | 最早检查点 | 单引擎超时 |
|---------|--------------|------------|------------|
| quick | 4 GiB | 1 MiB | 1800 秒 |
| nightly | 4 GiB | 1 MiB | 18000 秒 |

可用 `--length` 覆盖目标长度。通过结论只适用于报告中的引擎、种子策略、参数和实际检查长度；有限统计测试不能证明所有序列的统计质量。统计 PRNG 使用策略规定的固定种子，ChaCha20 使用 OS 熵，策略和冻结计划必须保持这两种配对。

## 引擎列表

| 引擎名（CLI 参数） | 类型号 | 输出位宽 | 输入流模式 |
|--------------------|--------|----------|------------|
| `xoshiro256`       | 统计 | 64-bit | `stdin64` |
| `xoroshiro128`     | 统计 | 64-bit | `stdin64` |
| `xoshiro128`       | 统计 | 32-bit | `stdin32` |
| `xoroshiro64`      | 统计 | 32-bit | `stdin32` |
| `splitmix64`       | 统计 | 64-bit | `stdin64` |
| `sfc64`            | 统计 | 64-bit | `stdin64` |
| `romuduojr`        | 统计 | 64-bit | `stdin64` |
| `chacha20`         | CSPRNG | 64-bit | `stdin64` |

引擎名不区分大小写，可带或不带 `**` 后缀（如 `xoshiro256` 等价 `xoshiro256**`）。

## 报告状态与退出码

驱动输出结构化状态，定义如下：
- `0 (pass)`: 具备有效统计报告、达到目标测试量、测试项 > 0 且无 FAIL 判定。
- `1 (statistical_failure)`: 统计报告出现 FAIL 或行首严重警告。
- `2 (environment_error)`: 工具缺失、启动失败、进程异常退出或报告证据损坏。
- `3 (inconclusive)`: 超时、取消、未达目标测试量或缺少有效结果。

## CI 集成

汇总器将 `reported_tested_bytes`、`test_count`、`run_suspicious_count` 的转换错误记录到对应项目，原因包含字段名，无法读取的数值在 JSON 中记为 `null`。其他项目及其证据路径继续保留，汇总 JSON、页面摘要和状态输出照常生成；整体按统计失败、环境异常、证据不足的既有优先级归并。身份不匹配仍先于数值证据分类。

在 Actions 页手动运行 [PractRand 工作流](../../.github/workflows/practrand-nightly.yml)，选择 profile、引擎和可选长度。默认使用 quick profile 检验全部八个引擎。工作流冻结计划、按引擎执行、上传独立报告并汇总结果；汇总不完整或出现失败时，工作流失败。

## 手动调用流程（不用 Python 驱动）

```bash
# 编译生成器
g++ -std=c++17 -O2 -Wall -Wextra -Wno-unknown-pragmas -I ../.. \
    -o gen_practrand_stream gen_practrand_stream.cpp
# （Windows 加 -lbcrypt；macOS 加 -framework Security）

# 管道到 PractRand（64位引擎使用 stdin64，32位引擎使用 stdin32）
./gen_practrand_stream sfc64 | ./PractRand_build/RNG_test stdin64 -tlmin 4GB -tlmax 4GB -te 1
```
