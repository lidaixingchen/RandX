# RandX

基于 **xoshiro/xoroshiro** 算法族的纯头文件伪随机数生成器库。

原始算法：[David Blackman & Sebastiano Vigna](http://prng.di.unimi.it/)
原始 C++ 封装：[Ryo Suzuki (Xoshiro-cpp)](https://github.com/Reputeless/Xoshiro-cpp)

> **⚠️ 安全声明**
>
> xoshiro / xoroshiro / SFC64 / RomuDuoJr / SplitMix64 引擎**均非 CSPRNG**，不可用于密码、密钥、会话 token 等安全场景。
> 安全场景请使用从 OS 熵初始化的 **`ChaCha20()`** 或 **`SecureRandomBytes()`**。显式 64 位种子构造的 ChaCha20 用于测试与复现；直接提供 key／nonce 时，调用方负责其安全来源。

## 版本选择

本文对应 RandX **2.1.0**。已发布版本、下载和对应源码见 [GitHub Releases](https://github.com/lidaixingchen/RandX/releases/latest)。使用 1.x 的项目请先看 [v1.5.0 使用说明](https://github.com/lidaixingchen/RandX/tree/v1.5.0)和[升级到 2.0](docs/升级到2.0.md)。两种 C++ 标准各选一份头文件，整个程序使用同一版本。

| 头文件 | 标准 | 命名空间 | 说明 |
|--------|------|----------|------|
| **RandX.hpp** | C++23 | `RandX` | Concepts 约束、8 引擎、便捷 API、编译期随机与 ranges 接口 |
| **RandX_Cpp17.hpp** | C++17 | `RandX` | SFINAE 约束、相同的 8 引擎及共同便捷 API |

两版本的共同算法由同一维护来源生成。相同种子和状态下，引擎原始输出一致；共同便捷 API 的跨标准行为由契约测试与 parity 验证。依赖标准库分布的结果还受标准库实现影响。

### 如何复现实验

| 要复现的内容 | 使用方式 | 需要保持一致的条件 |
| --- | --- | --- |
| 原始随机字与随机流 | 显式播种的内置统计引擎、`MakeStreamEngine`、[连续分流](docs/连续随机流.md) | 引擎类型、种子或原始状态、流编号、消耗顺序 |
| 中途保存与继续 | [`SaveState` 和 `RestoreState`](docs/状态快照.md) | 七种内置统计引擎按类型和布局版本恢复。调用方另行保存分布缓存与任务进度 |
| 不同标准库中的整数、洗牌、索引 | [`RandX::portable`](docs/确定性采样.md) | 同一满幅 32 位或 64 位输出范围、原始序列、参数、初始排列和调用顺序 |
| 普通整数分布、容器抽样、权重分布 | 默认 API 或显式引擎 | 还要固定标准库实现和版本。默认引擎按线程分别播种 |
| 浮点分布与带权无放回抽样 | 显式引擎、相同的分布状态 | 还要固定浮点精度、数学库和编译选项。舍入可能影响边界与排序 |

[入门示例](examples/getting_started.cpp)演示从同一状态重放一次抽取。需要跨标准库对照时，参见[确定性采样示例](examples/portable_sampling.cpp)与[固定序列](tests/fixtures/portable_sequences.txt)。

## API 参考文档

完整签名见 [Doxygen API 参考](https://lidaixingchen.github.io/RandX/)，调用方式与参数行为见 [API 详细参考](docs/API.md)。

本地生成：`doxygen Doxyfile`，输出到 `docs/api/html/`。

## 特性

**引擎**

- 8 引擎全覆盖（7 统计 PRNG + 1 ChaCha20 CSPRNG），含 SFC64 / RomuDuoJr 高速引擎
- 满足统一随机位生成器要求；C++23 使用 Concepts，C++17 使用 SFINAE
- 状态构造与恢复遵循各引擎的状态政策，Debug／Release 行为一致

**便捷 API**

- 基础生成 / 17 种统计分布 / 容器操作 / 字符串与 UUID / ranges 风格（仅 C++23）
- 线程局部默认引擎 `DefaultEngine()`，零配置即用；也支持传入自定义引擎
- `RandCanonical<T>` 提供 `[0,1)` 浮点采样；float／double 对满位宽引擎使用直通位提取，`RandReal(0,1)` 复用该路径
- `RandTriangular(min, peak, max)` 按最小值、众数和最大值采样三角分布，支持显式引擎重载

**编译期**

- PRNG 支持 `constexpr` 操作；`RandIntCE`、`ShuffleCE` / `ShuffledArray` 提供编译期采样与洗牌（仅 RandX.hpp）

**并行与状态**

- 支持跳跃的引擎提供 `jump()` / `longJump()` 与 `MakeStreamEngine` 多流接口；流间隔及每流消耗预算取决于引擎
- PRNG 提供 `serialize()` / `deserialize()`；数组状态引擎另提供 `operator<<` / `operator>>`
- [`StreamSequence`](docs/连续随机流.md) 按连续编号分配独立引擎，支持跨分段进位和编号耗尽检测。保存种子和 `next_id()` 的结果即可恢复分配进度
- [`SaveState` 与 `RestoreState`](docs/状态快照.md) 以带引擎名和版本的文本保存与恢复状态
- `discard(n)` 跳过指定数量的引擎输出

**安全**

- ChaCha20（RFC 8439）：默认构造从 OS 熵播种，自动模式输出达到重播种阈值后重新获取 OS 熵
- `SecureRandomBytes()` / `SecureSeed()` 直接使用跨平台 OS 密码学熵源：BCryptGenRandom / getrandom / SecRandomCopyBytes，读取失败抛异常

**播种**

- `RandomSeed()` 用于通用 PRNG 播种，依次尝试硬件随机、OS 熵、`std::random_device` 与最终兜底
- 7 个 PRNG 支持 `std::seed_seq`；`Reseed(seed)` 重置当前线程默认引擎以复现测试

**工程化**

- 消费者无需第三方库，CMake `find_package` / `FetchContent` 自动处理平台链接依赖；提供 vcpkg overlay 与本地 xmake 仓库
- 共同源码生成、共享契约测试、独立熵源故障测试与集中性能门禁；验证配置见[开发与验证](docs/开发与验证.md)

## 引擎一览

| 引擎 | 输出 | 状态数据 | 主要能力与场景 |
|------|------|----------|----------------|
| Xoshiro256StarStar | 64-bit | 32B | 默认通用 PRNG；支持 jump／longJump |
| Xoroshiro128StarStar | 64-bit | 16B | 较小状态；支持 jump／longJump |
| Xoshiro128StarStar | 32-bit | 16B | 32 位输出；支持 jump／longJump |
| Xoroshiro64StarStar | 32-bit | 8B | 小状态的 32 位输出 |
| SplitMix64 | 64-bit | 8B | 种子扩展与轻量随机序列 |
| SFC64 | 64-bit | 32B | 计数器结构的高速 PRNG |
| RomuDuoJr | 64-bit | 16B | 精简结构的高速 PRNG |
| **ChaCha20** | 64-bit | 48B 状态＋64B 缓存 | OS 熵播种与密码学随机输出 |

状态数据不等于对象大小；ChaCha20 还包含缓存位置、重播种计数及生命周期标记，实际对象布局由平台决定。各引擎实例需由单线程独立使用，默认引擎为线程局部对象。

## 快速上手

```cpp
#include "RandX.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>

int main()
{
    constexpr int DieFirstFace = 1;
    constexpr int DieLastFace = 6;
    constexpr std::size_t LabelLength = 16;
    constexpr std::size_t KeyLength = 32;
    constexpr std::uint64_t PrimaryStreamId = 0;
    constexpr std::uint64_t SecondaryStreamId = 1;

    // 普通模拟与随机标签
    std::cout << RandX::RandInt(DieFirstFace, DieLastFace) << '\n';
    std::cout << RandX::RandNormal() << '\n';        // 正态分布 N(0,1)
    std::cout << RandX::RandString(LabelLength) << '\n';
    std::cout << RandX::RandUUID() << '\n';          // UUID v4

    // 手动管理引擎
    RandX::Xoshiro256StarStar rng{ RandX::RandomSeed() };
    std::cout << RandX::RandInt(rng, DieFirstFace, DieLastFace) << '\n';
    rng.jump();  // 前进 2^128 步（并行子序列）

    // 多流并行
    auto stream0 = RandX::MakeStreamEngine<RandX::Xoshiro256StarStar>(PrimaryStreamId);
    auto stream1 = RandX::MakeStreamEngine<RandX::Xoshiro256StarStar>(SecondaryStreamId);
    std::cout << stream0() << ' ' << stream1() << '\n';

    // 编译期随机（仅 C++23）
    constexpr int dice = RandX::RandIntCE(DieFirstFace, DieLastFace);
    static_assert(dice >= DieFirstFace && dice <= DieLastFace);

    // 密码学安全
    RandX::ChaCha20 csprng;  // OS 熵自动播种
    std::cout << RandX::RandUUID(csprng) << '\n';
    std::array<std::uint8_t, KeyLength> key{};
    RandX::SecureRandomBytes(key.data(), key.size());
}
```

### 按位置抽样

| 场景 | 入口 | 可运行示例 |
| --- | --- | --- |
| 从大规模总体按固定映射选取少量位置 | `portable::RandSampleIndices(engine, size, count)` | [索引抽样](examples/portable_sampling.cpp) |
| 固定权重，允许重复抽中同一项 | `WeightedIndexDistribution dist(weights)`，每次调用 `dist(engine)` | [权重分布复用](examples/weighted_distribution.cpp) |
| 依次按剩余权重比例选择互异位置 | `RandWeightedSampleIndices(engine, weights, count)`，按原下标升序返回 | [带权抽样](examples/weighted_sampling.cpp) |

更多示例见 [examples/](examples/) 目录。

重复使用相同分布参数时，可以持有标准库分布并直接传入 RandX 引擎；批量输出使用 `std::generate_n` 和引用捕获，保留同一分布对象的缓存。输出迭代器支持已有范围填充、序列追加和关联容器插入。双版本完整示例见[分布复用与批量生成](examples/distribution_generation.cpp)，参数、状态和默认引擎使用规则见 [API 说明](docs/API.md#分布复用与标准库批量生成)。

## API 速查

| 分类 | 函数 | 说明 |
|------|------|------|
| 基础生成 | `RandInt(min, max)` | [min, max] 闭区间整数 |
| | `RandCanonical<T>()` / `RandCanonicalDouble()` / `RandCanonicalFloat()` | [0,1) 浮点数 |
| | `RandReal(min, max)` | [min, max) 浮点数 |
| | `RandBool(p)` | 概率 p 为 true |
| | `RandChar(min, max)` / `RandChar(CharSet)` | 随机字符 / 预设字符集 |
| | `RandBits<N>()` | N 位随机整数 |
| 分布 | `RandNormal` `RandExp` `RandPoisson` `RandGamma` `RandBeta` `RandBinomial` `RandBernoulli` `RandLogNormal` `RandGeometric` `RandCauchy` `RandWeibull` `RandExtremeValue` `RandChiSquared` `RandStudentT` `RandFisherF` `RandWeighted` `RandTriangular` | 17 种统计分布与权重选取 |
| 容器 | `RandElement` / `RandSample` / `RandShuffle` / `RandPermutation` / `RandFill` / `RandVector` | 容器版 + 迭代器版 |
| 索引抽样 | `RandSampleIndices` / [`RandWeightedSampleIndices`](docs/带权索引抽样.md) | 均匀或带权无放回选取位置 |
| 权重复用 | [`WeightedIndexDistribution`](docs/权重分布复用.md) | 一次校验权重，重复抽取原下标 |
| 确定性采样 | `portable::RandInt` / `portable::RandShuffle` / `portable::RandSampleIndices` | 指定引擎，跨标准库固定映射 |
| ranges | `ranges::RandElement` / `RandSample` / `RandShuffle` / `RandFill` | 仅 C++23 |
| 字符串 | `RandString(len, charset)` / `RandUUID()` | 随机字符串 / UUID v4 |
| 编译期 | `RandIntCE<T, Seed>(min, max)` / `ShuffleCE` / `ShuffledArray` | 仅 C++23 |
| 序列化 | `serialize()` / `deserialize()` | PRNG 状态持久化 |
| | `operator<<` / `operator>>` / `EngineStateTraits` | 数组状态引擎的流式输入输出与状态规则 |
| | `SaveState` / `RestoreState` | 七种内置统计引擎的版本化文本快照 |
| CSPRNG | `ChaCha20()` / `reseed()` / `SecureRandomBytes()` / `SecureSeed()` / `IsOsCryptoEntropyAvailable()` | 密码学安全 |
| 引擎控制 | `jump()` / `longJump()` / `discard(n)` / `MakeStreamEngine` / `StreamSequence` / `Reseed(seed)` / `RandomSeed()` | 并行与播种 |

> CharSet 枚举：`Alphanumeric` / `Alpha` / `Lower` / `Upper` / `Digit` / `Hex` / `Printable` / `Base64` / `Base64UrlSafe`。
> 普通运行时采样的默认重载使用线程局部 `Xoshiro256StarStar`，也提供显式引擎重载，例如 `RandInt(rng, min, max)`。安全接口直接使用 OS 熵；编译期随机使用模板种子。

`RandTriangular(min, peak, max)` 将 `peak` 作为众数，要求三个有限参数满足 `min <= peak <= max`。非退化结果位于 `[min, max)`；三个参数相等时原样返回且不消耗引擎。完整参数边界、浮点条件及构建配置见 [API 参考](docs/API.md)。

`RandSample` 的结果元素须可复制构造，并能从迭代器解引用及随机访问索引结果转换为值类型；输入迭代器路径还要求能从解引用结果赋值。`RandElement` 的左值容器入口保留元素引用或代理，右值容器入口按值返回，因此要求索引结果可转换为值类型。C++17 容器入口要求 `begin()`、`end()` 类型相同；C++23 的迭代器和 ranges 入口支持相应哨兵。

自定义 `MakeStreamEngine` 引擎须能从种子构造、提供返回 `void` 的 `jump()`，并可从引擎右值或左值构造返回对象；显式移动及显式复制构造均可用于建流。

完整签名与参数说明见 [Doxygen API 参考](https://lidaixingchen.github.io/RandX/)。

## 安全选型

| 场景 | 推荐 | 理由 |
|------|------|------|
| 模拟 / 游戏 / 蒙特卡洛 | `Xoshiro256StarStar` | 默认通用引擎 |
| 大量普通随机生成 | `SFC64` / `RomuDuoJr` | 根据目标工作负载测量选型 |
| 并行子序列 | `MakeStreamEngine` + jump | 按引擎的间隔与消耗预算划分状态子序列 |
| **密码 / 密钥 / token** | **OS 熵初始化的 `ChaCha20()`** 或 **`SecureRandomBytes()`** | 可信熵源初始化与密码学随机输出 |

> 核心判别：如果"输出可预测"会造成损害 → 必须用 CSPRNG；否则用统计 PRNG。
> `IsOsCryptoEntropyAvailable()` 是编译期平台能力查询，不检测运行时熵源健康状况。返回 false 表示当前目标缺少支持的 OS 密码学接口；安全接口读取失败抛 `std::runtime_error`。通用 `RandomSeed()` 的回退链用于普通 PRNG 播种。

ChaCha20 默认构造启用自动重播种，阈值为输出 2^20 字节；显式种子和直接 key／nonce 构造关闭自动重播种。`reseed()` 从 OS 熵更新密钥和 nonce，保持实例原有的自动重播种设置。默认 `RandString()`、`RandUUID()` 使用普通 PRNG，安全场景传入可信初始化的 ChaCha20。

ChaCha20 生命周期中的敏感材料擦除由头文件后端处理。CMake 的 `RANDX_USE_PORTABLE_SECURE_WIPE` 与 `RANDX_USE_APPLE_MEMSET_S` 默认为 `OFF`；启用后选项定义随对应 RandX INTERFACE 目标传播。一个程序内所有包含 RandX 的翻译单元必须使用相同设置；Apple 的 `memset_s` 选项还统一定义 `__STDC_WANT_LIB_EXT1__=1`。直接包含头文件时应在整个程序的构建配置中一致设置这些宏，详细说明见 [API 参考](docs/API.md)。

## 安装与集成

使用 CMake FetchContent 时固定所需的发布标签。使用包管理器时，从[主分支](https://github.com/lidaixingchen/RandX/tree/master)获取随发布归档登记的 vcpkg overlay 和 xmake 配方。官方包仓库的收录情况见[发布流程](docs/RELEASING.md#渠道概览)。

两个头文件都带有 UTF-8 签名，MSVC 可直接识别源码编码。若项目自身也使用 UTF-8 源码和字符串，CMake 项目可在 `if(MSVC)` 中设置 `target_compile_options(myapp PRIVATE /utf-8)`，xmake 项目在对应目标中设置 `set_encodings("utf-8")`。

### CMake FetchContent

选择与头文件对应的 CMake 目标，自动传播语言标准及平台链接依赖：

```cmake
include(FetchContent)
FetchContent_Declare(RandX
    GIT_REPOSITORY https://github.com/lidaixingchen/RandX.git
    GIT_TAG v2.1.0
)
FetchContent_MakeAvailable(RandX)
target_link_libraries(myapp PRIVATE RandX::Cpp23)
```

使用 `RandX_Cpp17.hpp` 时选择 `RandX::Cpp17`。通用目标 `RandX::RandX` 的最低标准为 C++17，使用 `RandX.hpp` 的消费者需另外启用 C++23。

### vcpkg（overlay 模式）

```bash
vcpkg install randx --classic --overlay-ports=path/to/this/repo/ports
```

安装的版本由 [overlay 清单](https://github.com/lidaixingchen/RandX/blob/master/ports/randx/vcpkg.json) 指定。

### xrepo / xmake

```bash
xrepo add-repo local-randx path/to/this/repo/packaging/xmake-repo
xrepo install "local-randx@randx 2.1.0"
```

可选版本见[本地仓库配方](https://github.com/lidaixingchen/RandX/blob/master/packaging/xmake-repo/packages/r/randx/xmake.lua)。

### find_package

安装 RandX 后，消费者可以通过配置包选择标准对应的导出目标：

```cmake
find_package(RandX 2 CONFIG REQUIRED)
target_link_libraries(myapp PRIVATE RandX::Cpp23)
```

使用 C++17 头文件时链接 `RandX::Cpp17`。CMake 安装包导出所需的 bcrypt／Security 平台链接依赖。

维护者发布流程见 [docs/RELEASING.md](docs/RELEASING.md)。

## 开发与测试

维护流程与可执行命令见[开发与验证](docs/开发与验证.md)，覆盖共同源码生成、两标准测试、固定重排、契约注册核对、熵源故障、覆盖率、性能门禁与消费者构建。统计质量测试可在本地执行，或由维护者启用 [PractRand 工作流](.github/workflows/practrand-nightly.yml) 后按需手动触发。

生产头文件从 `src/header_sources/` 生成，仓库提交包含可独立使用的两份产物。维护工具使用 Python；消费者无需生成器。功能规划与完成状态见[路线图](docs/ROADMAP.md)。

## 编译要求

| 头文件 | 最低语言标准 | 编译模式 |
|--------|--------------|----------|
| RandX.hpp | C++23 | GCC／Clang 的 C++23 模式；MSVC 使用支持当前特性的 C++23 模式 |
| RandX_Cpp17.hpp | C++17 | 对应编译器的 C++17 或更高标准模式 |

验证工具链以 [CI 配置](.github/workflows/ci.yml)为准，MSVC 的项目 C++23 测试使用 `/std:c++23preview`。直接集成时 Windows 链接 bcrypt，macOS 链接 Security framework，Linux 无额外链接依赖；CMake 目标自动处理这些依赖。

## 变更记录

完整版本演进见 [CHANGELOG.md](CHANGELOG.md)。

## 致谢

- 算法设计：David Blackman & Sebastiano Vigna
- 原始 C++ 封装：Ryo Suzuki ([Xoshiro-cpp](https://github.com/Reputeless/Xoshiro-cpp), MIT License)
