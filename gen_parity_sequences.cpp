// 跨标准序列一致性生成器（参考 gen_sequences.cpp）
//
// 同一份源文件分别编译两次：
//   g++ -std=c++23 -I . gen_parity_sequences.cpp                       → 使用 RandX.hpp
//   g++ -std=c++17 -I . -DRANDX_PARITY_CPP17 gen_parity_sequences.cpp    → 使用 RandX_Cpp17.hpp
// 固定种子输出各引擎与便捷 API 的序列，供 CI 逐字节比对（cmp/fc），
// 用于机械保证「双头文件输出序列完全一致」这一核心不变量。
// 仅使用两个头文件的公共交集 API，不涉及编译期随机 / ranges 特性。
#ifdef RANDX_PARITY_CPP17
#include "RandX_Cpp17.hpp"
#else
#include "RandX.hpp"
#endif
#include "tests/common/sampling_observations.hpp"

#include <array>
#include <numeric>
#include <cinttypes>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cfloat>
#include <list>
#include <limits>
#include <string>
#include <type_traits>
#include <vector>

namespace
{
	constexpr std::uint64_t kSeed = 12345;
#ifndef RANDX_PARITY_HISTORICAL_API_SET
	constexpr int kTriangularSampleCount = 8;
	constexpr double kTriangularMinimum = -2.0;
	constexpr double kTriangularSymmetricPeak = 1.5;
	constexpr double kTriangularMaximum = 5.0;
	constexpr double kTriangularLeftSkewedPeak = -1.25;
	constexpr double kTriangularRightSkewedPeak = 4.25;
	constexpr double kTriangularDegenerateValue = 7.0;

	template <class T>
	void DumpFloatingBits(const T value)
	{
		if constexpr (std::is_same_v<T, long double>)
		{
			std::printf("  %.*La\n", (LDBL_MANT_DIG + 3) / 4, value);
		}
		else if constexpr (sizeof(T) == sizeof(std::uint32_t))
		{
			std::uint32_t bits{};
			std::memcpy(&bits, &value, sizeof(value));
			std::printf("  %08" PRIx32 "\n", bits);
		}
		else
		{
			static_assert(sizeof(T) == sizeof(std::uint64_t), "parity observation supports float and double");
			std::uint64_t bits{};
			std::memcpy(&bits, &value, sizeof(value));
			std::printf("  %016" PRIx64 "\n", bits);
		}
	}

	template <class Engine, class T>
	void DumpTriangularObservations(const char* engineName, const char* typeName)
	{
		struct Parameters
		{
			const char* name;
			T minimum;
			T peak;
			T maximum;
		};

		const Parameters cases[] = {
			{"symmetric", static_cast<T>(kTriangularMinimum), static_cast<T>(kTriangularSymmetricPeak), static_cast<T>(kTriangularMaximum)},
			{"left_skewed", static_cast<T>(kTriangularMinimum), static_cast<T>(kTriangularLeftSkewedPeak), static_cast<T>(kTriangularMaximum)},
			{"right_skewed", static_cast<T>(kTriangularMinimum), static_cast<T>(kTriangularRightSkewedPeak), static_cast<T>(kTriangularMaximum)},
			{"minimum_endpoint", static_cast<T>(kTriangularMinimum), static_cast<T>(kTriangularMinimum), static_cast<T>(kTriangularMaximum)},
			{"maximum_endpoint", static_cast<T>(kTriangularMinimum), static_cast<T>(kTriangularMaximum), static_cast<T>(kTriangularMaximum)},
			{"degenerate", static_cast<T>(kTriangularDegenerateValue), static_cast<T>(kTriangularDegenerateValue), static_cast<T>(kTriangularDegenerateValue)}
		};

		for (const Parameters& parameters : cases)
		{
			Engine engine{kSeed};
			std::printf("[api] RandTriangular<%s>(%s, %s)\n", typeName, engineName, parameters.name);
			for (int sample = 0; sample < kTriangularSampleCount; ++sample)
				DumpFloatingBits(RandX::RandTriangular(engine, parameters.minimum, parameters.peak, parameters.maximum));

			const auto state = engine.serialize();
			std::printf("  state:");
			for (const auto word : state)
				std::printf(" %llu", static_cast<unsigned long long>(word));
			std::printf("\n");
		}
	}

	void DumpTriangularObservations()
	{
		DumpTriangularObservations<RandX::Xoshiro128StarStar, float>("Xoshiro128StarStar", "float");
		DumpTriangularObservations<RandX::Xoshiro128StarStar, double>("Xoshiro128StarStar", "double");
		DumpTriangularObservations<RandX::Xoshiro256StarStar, float>("Xoshiro256StarStar", "float");
		DumpTriangularObservations<RandX::Xoshiro256StarStar, double>("Xoshiro256StarStar", "double");
		std::printf("[format] long double digits=%d max_exp=%d\n", LDBL_MANT_DIG, LDBL_MAX_EXP);
		DumpTriangularObservations<RandX::Xoshiro128StarStar, long double>("Xoshiro128StarStar", "long double");
		DumpTriangularObservations<RandX::Xoshiro256StarStar, long double>("Xoshiro256StarStar", "long double");
	}
#endif

	// 原始输出序列：固定种子，打印前 count 个输出
	template <class Engine>
	void DumpEngine(const char* name, const int count = 64)
	{
		Engine rng{ kSeed };
		std::printf("[engine] %s seed=%" PRIu64 "\n", name, kSeed);
		for (int i = 0; i < count; ++i)
			std::printf("  %llu\n", static_cast<unsigned long long>(rng()));
	}

	// jump / longJump / discard 后的序列
	template <class Engine>
	void DumpJumpDiscard(const char* name)
	{
		std::printf("[jump] %s seed=%" PRIu64 "\n", name, kSeed);
		{
			Engine rng{ kSeed };
			rng.jump();
			for (int i = 0; i < 8; ++i)
				std::printf("  %llu\n", static_cast<unsigned long long>(rng()));
		}
		std::printf("[longJump] %s seed=%" PRIu64 "\n", name, kSeed);
		{
			Engine rng{ kSeed };
			rng.longJump();
			for (int i = 0; i < 8; ++i)
				std::printf("  %llu\n", static_cast<unsigned long long>(rng()));
		}
		std::printf("[discard(1000)] %s seed=%" PRIu64 "\n", name, kSeed);
		{
			Engine rng{ kSeed };
			rng.discard(1000);
			for (int i = 0; i < 8; ++i)
				std::printf("  %llu\n", static_cast<unsigned long long>(rng()));
		}
	}

	// 多流并行：MakeStreamEngine 各子流前几个输出
	template <class Engine>
	void DumpStreams(const char* name)
	{
		std::printf("[streams] %s seed=%" PRIu64 "\n", name, kSeed);
		for (std::uint64_t stream = 0; stream < 4; ++stream)
		{
			Engine rng = RandX::MakeStreamEngine<Engine>(stream, kSeed);
			std::printf("  stream %llu:\n", static_cast<unsigned long long>(stream));
			for (int i = 0; i < 4; ++i)
				std::printf("    %llu\n", static_cast<unsigned long long>(rng()));
		}
	}

	// 序列化状态（推进 100 步后），验证状态演化一致
	template <class Engine>
	void DumpSerializedState(const char* name)
	{
		Engine rng{ kSeed };
		rng.discard(100);
		const auto state = rng.serialize();
		std::printf("[serialize] %s seed=%" PRIu64 " after discard(100)\n", name, kSeed);
		for (const auto v : state)
			std::printf("  %llu\n", static_cast<unsigned long long>(v));
	}

	// 便捷 API：显式引擎重载，每个 API 使用独立的固定种子引擎
	void DumpConvenienceApis()
	{
		using RandX::Xoshiro256StarStar;

		std::printf("[api] RandInt(engine, -1000, 1000)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			for (int i = 0; i < 32; ++i)
				std::printf("  %d\n", RandX::RandInt(eng, -1000, 1000));
		}
		std::printf("[api] RandInt<uint64>(engine, 0, max)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			for (int i = 0; i < 8; ++i)
				std::printf("  %" PRIu64 "\n",
					RandX::RandInt<std::uint64_t>(eng, 0, UINT64_MAX));
		}
		std::printf("[api] RandReal(engine, 0.0, 1.0)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			for (int i = 0; i < 32; ++i)
				std::printf("  %a\n", RandX::RandReal(eng, 0.0, 1.0));
		}
		std::printf("[api] RandReal<float>(engine, 0.0f, 1.0f)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			for (int i = 0; i < 32; ++i)
				std::printf("  %a\n", static_cast<double>(RandX::RandReal(eng, 0.0f, 1.0f)));
		}
		std::printf("[api] RandCanonical<double>(engine)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			for (int i = 0; i < 16; ++i)
				std::printf("  %a\n", RandX::RandCanonical<double>(eng));
		}
		std::printf("[api] RandCanonical<float>(engine)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			for (int i = 0; i < 16; ++i)
				std::printf("  %a\n", static_cast<double>(RandX::RandCanonical<float>(eng)));
		}
		std::printf("[api] RandBool(engine, 0.3)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			for (int i = 0; i < 32; ++i)
				std::printf("  %d\n", RandX::RandBool(eng, 0.3) ? 1 : 0);
		}
		std::printf("[api] RandBernoulli(engine, 0.7)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			for (int i = 0; i < 32; ++i)
				std::printf("  %d\n", RandX::RandBernoulli(eng, 0.7) ? 1 : 0);
		}
		std::printf("[api] RandChar(engine, 'a', 'z')\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			for (int i = 0; i < 32; ++i)
				std::printf("  %d\n", static_cast<int>(RandX::RandChar(eng, 'a', 'z')));
		}
		std::printf("[api] RandBits<N>(engine)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			std::printf("  bits<1>:\n");
			for (int i = 0; i < 8; ++i)
				std::printf("  %" PRIu64 "\n", RandX::RandBits<1>(eng));
			std::printf("  bits<17>:\n");
			for (int i = 0; i < 8; ++i)
				std::printf("  %" PRIu64 "\n", RandX::RandBits<17>(eng));
			std::printf("  bits<64>:\n");
			for (int i = 0; i < 8; ++i)
				std::printf("  %" PRIu64 "\n", RandX::RandBits<64>(eng));
		}
		std::printf("[api] RandNormal(engine, 0.0, 1.0)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			for (int i = 0; i < 16; ++i)
				std::printf("  %a\n", RandX::RandNormal(eng, 0.0, 1.0));
		}
		std::printf("[api] RandExp(engine, 1.5)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			for (int i = 0; i < 16; ++i)
				std::printf("  %a\n", RandX::RandExp(eng, 1.5));
		}
		std::printf("[api] RandPoisson(engine, 4.0)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			for (int i = 0; i < 16; ++i)
				std::printf("  %d\n", RandX::RandPoisson(eng, 4.0));
		}
		std::printf("[api] RandGamma(engine, 2.0, 3.0)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			for (int i = 0; i < 16; ++i)
				std::printf("  %a\n", RandX::RandGamma(eng, 2.0, 3.0));
		}
		std::printf("[api] RandBinomial(engine, 20, 0.4)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			for (int i = 0; i < 16; ++i)
				std::printf("  %d\n", RandX::RandBinomial(eng, 20, 0.4));
		}
#ifndef RANDX_PARITY_HISTORICAL_API_SET
		{
			constexpr std::uint64_t trials = std::uint64_t{1} << 60;
			constexpr double probability = 0x1p-60;
			constexpr float shape = 0x1p-7f;
			constexpr float scale = 0x1p-100f;
			constexpr int count = 16;
			Xoshiro256StarStar eng{ kSeed };
			std::printf("[api] RandBinomial rare events and RandWeibull small scale\n");
			for (int i = 0; i < count; ++i)
			{
				const auto events = RandX::RandBinomial(eng, trials, probability);
				const auto sample = RandX::RandWeibull(eng, shape, scale);
				std::printf("  %" PRIu64 " %a\n", events, static_cast<double>(sample));
			}
			constexpr auto max_trials = (std::numeric_limits<std::uint64_t>::max)();
			constexpr double rare_probability = 0x1p-51;
			std::printf("[api] RandBinomial full-width trials\n");
			for (int i = 0; i < count; ++i)
			{
				const auto rare = RandX::RandBinomial(eng, max_trials, rare_probability);
				const auto balanced = RandX::RandBinomial(eng, max_trials, 0.5);
				std::printf("  %" PRIu64 " %" PRIu64 "\n", rare, balanced);
			}
			std::printf("  next=%" PRIu64 "\n", eng());
		}
#endif
		std::printf("[api] RandLogNormal(engine, 0.0, 0.5)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			for (int i = 0; i < 16; ++i)
				std::printf("  %a\n", RandX::RandLogNormal(eng, 0.0, 0.5));
		}
		std::printf("[api] RandGeometric(engine, 0.25)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			for (int i = 0; i < 16; ++i)
				std::printf("  %d\n", RandX::RandGeometric(eng, 0.25));
		}
		{
			const auto dumpGeometricBoundary = [](auto type)
			{
				using T = decltype(type);
				constexpr int SampleCount = 32;
				const double probability = 1.0 / (static_cast<double>((std::numeric_limits<T>::max)()) + 1.0);
				Xoshiro256StarStar eng{ kSeed };
				std::printf("[api] RandGeometric integer boundary digits=%d\n", std::numeric_limits<T>::digits);
				for (int i = 0; i < SampleCount; ++i)
				{
					try
					{
						const auto value = RandX::RandGeometric<Xoshiro256StarStar, T>(eng, probability);
						std::printf("  %llu\n", static_cast<unsigned long long>(value));
					}
					catch (const std::overflow_error&)
					{
						std::printf("  overflow\n");
					}
				}
				std::printf("  next=%llu\n", static_cast<unsigned long long>(eng()));
			};
			dumpGeometricBoundary(std::int16_t{});
			dumpGeometricBoundary(std::uint16_t{});
			dumpGeometricBoundary(std::int64_t{});
			dumpGeometricBoundary(std::uint64_t{});
			constexpr double SmallProbability = 1e-17;
			constexpr int SampleCount = 32;
			Xoshiro256StarStar eng64{ kSeed };
			RandX::Xoshiro128StarStar eng32{ kSeed };
			std::printf("[api] RandGeometric large integer low bits\n");
			for (int i = 0; i < SampleCount; ++i)
			{
				std::printf("  64=%llu 32=%llu\n",
					static_cast<unsigned long long>(RandX::RandGeometric<Xoshiro256StarStar, std::uint64_t>(eng64, SmallProbability)),
					static_cast<unsigned long long>(RandX::RandGeometric<RandX::Xoshiro128StarStar, std::uint64_t>(eng32, SmallProbability)));
			}
		}
		std::printf("[api] RandCauchy(engine, 0.0, 1.0)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			for (int i = 0; i < 16; ++i)
				std::printf("  %a\n", RandX::RandCauchy(eng, 0.0, 1.0));
		}
		std::printf("[api] RandElement(engine, first, last)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			std::vector<int> v;
			for (int i = 0; i < 100; ++i)
				v.push_back(i);
			for (int i = 0; i < 8; ++i)
				std::printf("  %d\n", *RandX::RandElement(eng, v.begin(), v.end()));
		}
		std::printf("[api] RandSample(engine, first, last, 10)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			std::vector<int> v;
			for (int i = 0; i < 100; ++i)
				v.push_back(i);
			const auto sample = RandX::RandSample(eng, v.begin(), v.end(), 10);
			for (const int x : sample)
				std::printf("  %d\n", x);
		}
		{
			constexpr std::size_t PopulationSize = 256;
			constexpr std::size_t SparseSampleSize = 3;
			const std::size_t sampleSizes[] = {
				SparseSampleSize, PopulationSize / 2, PopulationSize / 2 + 1,
				(std::numeric_limits<std::size_t>::max)()
			};
			Xoshiro256StarStar eng{ kSeed };
			std::vector<int> population(PopulationSize);
			for (std::size_t i = 0; i < PopulationSize; ++i)
				population[i] = static_cast<int>(i);
			std::printf("[api] RandSample(engine, container)\n");
			for (const auto sampleSize : sampleSizes)
			{
				const auto sample = RandX::RandSample(eng, population, sampleSize);
				std::printf("  size=%zu\n", sample.size());
				for (const int value : sample)
					std::printf("  %d\n", value);
			}
		}
		std::printf("[api] RandSample hash-set branch (engine, first, last, 10 of 10000)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			std::vector<int> v;
			for (int i = 0; i < 10000; ++i)
				v.push_back(i);
			const auto sample = RandX::RandSample(eng, v.begin(), v.end(), 10);
			for (const int x : sample)
				std::printf("  %d\n", x);
		}
		std::printf("[api] RandSample reservoir branch (engine, list first, last, 5 of 50)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			std::list<int> lst;
			for (int i = 0; i < 50; ++i)
				lst.push_back(i);
			const auto sample = RandX::RandSample(eng, lst.begin(), lst.end(), 5);
			for (const int x : sample)
				std::printf("  %d\n", x);
		}
		std::printf("[api] RandFill(engine, first, last, 0, 999)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			std::vector<int> v(16);
			RandX::RandFill(eng, v.begin(), v.end(), 0, 999);
			for (const int x : v)
				std::printf("  %d\n", x);
		}
		std::printf("[api] RandVector(engine, 0, 999, 16)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			const auto v = RandX::RandVector(eng, 0, 999, 16);
			for (const int x : v)
				std::printf("  %d\n", x);
		}
		std::printf("[api] RandWeighted(engine, weights)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			const std::vector<double> weights{ 1.0, 2.0, 3.0, 4.0 };
			for (int i = 0; i < 16; ++i)
				std::printf("  %zu\n", RandX::RandWeighted(eng, weights));
		}
		std::printf("[api] RandString(engine, 32, CharSet)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			std::printf("  %s\n", RandX::RandString(eng, 32, RandX::CharSet::Alphanumeric).c_str());
			std::printf("  %s\n", RandX::RandString(eng, 32, RandX::CharSet::Hex).c_str());
			std::printf("  %s\n", RandX::RandString(eng, 32, RandX::CharSet::Base64UrlSafe).c_str());
			std::printf("  %s\n", RandX::RandString(eng, 32, "abcdef").c_str());
		}
		std::printf("[api] RandUUID(engine)\n");
		{
			Xoshiro256StarStar eng{ kSeed };
			for (int i = 0; i < 4; ++i)
				std::printf("  %s\n", RandX::RandUUID(eng).c_str());
		}
		std::printf("[api] 32-bit engine RandCanonical and RandUUID\n");
		{
			RandX::Xoshiro128StarStar eng32{ kSeed };
			for (int i = 0; i < 8; ++i)
				std::printf("  canonical_d: %a\n", RandX::RandCanonical<double>(eng32));
			for (int i = 0; i < 8; ++i)
				std::printf("  canonical_f: %a\n", static_cast<double>(RandX::RandCanonical<float>(eng32)));
			for (int i = 0; i < 4; ++i)
				std::printf("  uuid: %s\n", RandX::RandUUID(eng32).c_str());
		}
	}

	// 便捷 API：默认线程局部引擎路径，通过 Reseed 固定种子
	void DumpDefaultEngineApis()
	{
		std::printf("[default] RandInt(-100, 100)\n");
		RandX::Reseed(kSeed);
		for (int i = 0; i < 16; ++i)
			std::printf("  %d\n", RandX::RandInt(-100, 100));

		std::printf("[default] RandReal()\n");
		RandX::Reseed(kSeed);
		for (int i = 0; i < 8; ++i)
			std::printf("  %a\n", RandX::RandReal());

		std::printf("[default] RandShuffle(v)\n");
		RandX::Reseed(kSeed);
		{
			std::vector<int> v;
			for (int i = 0; i < 16; ++i)
				v.push_back(i);
			RandX::RandShuffle(v);
			for (const int x : v)
				std::printf("  %d\n", x);
		}

		std::printf("[default] RandPermutation(16)\n");
		RandX::Reseed(kSeed);
		for (const std::size_t x : RandX::RandPermutation(16))
			std::printf("  %zu\n", x);

		std::printf("[default] RandString(16, CharSet::Hex)\n");
		RandX::Reseed(kSeed);
		std::printf("  %s\n", RandX::RandString(16, RandX::CharSet::Hex).c_str());

		std::printf("[default] RandUUID()\n");
		RandX::Reseed(kSeed);
		std::printf("  %s\n", RandX::RandUUID().c_str());

		std::printf("[default] RandSample(container, 5)\n");
		RandX::Reseed(kSeed);
		{
			std::vector<int> v;
			for (int i = 0; i < 20; ++i)
				v.push_back(i * 3);
			const auto sample = RandX::RandSample(v, 5);
			for (const int x : sample)
				std::printf("  %d\n", x);
		}
	}

#ifndef RANDX_PARITY_HISTORICAL_API_SET
	constexpr std::size_t kSparsePopulation = 1'000'000'000;
	constexpr std::size_t kSparseCount = 5;
	constexpr std::size_t kDensePopulation = 12;
	constexpr std::size_t kDenseCount = 9;

	template <class Range>
	void DumpIndices(const Range& values)
	{
		for (const auto value : values)
			std::printf(" %zu", value);
		std::printf("\n");
	}

	template <class Engine>
	void DumpPortableObservations()
	{
		Engine engine{kSeed};
		constexpr std::int64_t lower = (std::numeric_limits<std::int64_t>::min)();
		constexpr std::int64_t upper = 31;
		constexpr std::size_t draws = 24;
		std::printf("[portable] %s\n", RandX::SaveState(engine).c_str());
		for (std::size_t i = 0; i < draws; ++i)
			std::printf(" %" PRId64, RandX::portable::RandInt(engine, lower, upper));
		std::printf("\n");
		std::array<std::size_t, kDensePopulation> values{};
		std::iota(values.begin(), values.end(), std::size_t{0});
		RandX::portable::RandShuffle(engine, values);
		DumpIndices(values);
		DumpIndices(RandX::portable::RandSampleIndices(engine, kSparsePopulation, kSparseCount));
		DumpIndices(RandX::portable::RandSampleIndices(engine, kDensePopulation, kDenseCount));
		std::printf("  %s\n", RandX::SaveState(engine).c_str());
	}

	void DumpPortableObservations()
	{
		DumpPortableObservations<RandX::Xoshiro128StarStar>();
		DumpPortableObservations<RandX::Xoshiro256StarStar>();
	}

	template <class Engine>
	void DumpSamplingAndStreamObservations()
	{
		constexpr std::array weights{1, 0, 3, 7, 5, 0, 2};
		constexpr std::size_t count = 3;
		constexpr auto segmentEnd = (std::numeric_limits<std::uint32_t>::max)();
		RandX::StreamSequence<Engine> streams(kSeed, segmentEnd);
		RandX::WeightedIndexDistribution distribution(weights);
		constexpr std::size_t streamsToObserve = 3;
		for (std::size_t i = 0; i < streamsToObserve; ++i)
		{
			auto engine = streams.next();
			const auto snapshot = RandX::SaveState(engine);
			std::printf("[stream] %s\n", snapshot.c_str());
			for (std::size_t j = 0; j < weights.size(); ++j)
				std::printf(" %zu", distribution(engine));
			std::printf("\n");
			DumpIndices(RandX::RandWeightedSampleIndices(engine, weights, count));
			DumpIndices(RandX::RandSampleIndices(engine, kSparsePopulation, kSparseCount));
			DumpIndices(RandX::RandSampleIndices(engine, kDensePopulation, kDenseCount));
			std::printf("  %s\n", RandX::SaveState(engine).c_str());
			RandX::RestoreState(engine, snapshot);
			std::printf("  %" PRIu64 "\n", static_cast<std::uint64_t>(engine()));
		}
	}
#endif
}

int main(int argc, char** argv)
{
#ifndef RANDX_PARITY_HISTORICAL_API_SET
	if (argc == 2 && std::strcmp(argv[1], "--portable-only") == 0)
	{
		DumpPortableObservations();
		return 0;
	}
	if (argc == 2 && std::strcmp(argv[1], "--triangular-only") == 0)
	{
		DumpTriangularObservations();
		return 0;
	}
#endif
	if (argc == 2 && std::strcmp(argv[1], "--sampling-only") == 0)
	{
		SamplingObservations::RunSamplingOnly();
		return 0;
	}
	if (argc != 1)
	{
#ifdef RANDX_PARITY_HISTORICAL_API_SET
		std::fprintf(stderr, "usage: gen_parity_sequences --sampling-only\n");
#else
		std::fprintf(stderr, "usage: gen_parity_sequences [--sampling-only|--triangular-only|--portable-only]\n");
#endif
		return 2;
	}

	// 8 引擎原始序列（ChaCha20 使用显式种子构造，确定性）
	DumpEngine<RandX::Xoshiro256StarStar>("Xoshiro256StarStar");
	DumpEngine<RandX::Xoroshiro128StarStar>("Xoroshiro128StarStar");
	DumpEngine<RandX::Xoshiro128StarStar>("Xoshiro128StarStar");
	DumpEngine<RandX::Xoroshiro64StarStar>("Xoroshiro64StarStar");
	DumpEngine<RandX::SplitMix64>("SplitMix64");
	DumpEngine<RandX::SFC64>("SFC64");
	DumpEngine<RandX::RomuDuoJr>("RomuDuoJr");
	DumpEngine<RandX::ChaCha20>("ChaCha20");

	// jump / longJump / discard
	DumpJumpDiscard<RandX::Xoshiro256StarStar>("Xoshiro256StarStar");
	DumpJumpDiscard<RandX::Xoroshiro128StarStar>("Xoroshiro128StarStar");
	DumpJumpDiscard<RandX::Xoshiro128StarStar>("Xoshiro128StarStar");

	// 多流并行
	DumpStreams<RandX::Xoshiro256StarStar>("Xoshiro256StarStar");
	DumpStreams<RandX::Xoroshiro128StarStar>("Xoroshiro128StarStar");

	// 序列化状态
	DumpSerializedState<RandX::Xoshiro256StarStar>("Xoshiro256StarStar");
	DumpSerializedState<RandX::Xoroshiro128StarStar>("Xoroshiro128StarStar");

	// 便捷 API（显式引擎 + 默认引擎两条路径）
	DumpConvenienceApis();
	DumpDefaultEngineApis();
#ifndef RANDX_PARITY_HISTORICAL_API_SET
	DumpTriangularObservations();
#endif
	SamplingObservations::RunDefaultCases();
#ifndef RANDX_PARITY_HISTORICAL_API_SET
	DumpPortableObservations();
	DumpSamplingAndStreamObservations<RandX::Xoshiro128StarStar>();
	DumpSamplingAndStreamObservations<RandX::Xoroshiro128StarStar>();
	DumpSamplingAndStreamObservations<RandX::Xoshiro256StarStar>();
#endif
	return 0;
}
