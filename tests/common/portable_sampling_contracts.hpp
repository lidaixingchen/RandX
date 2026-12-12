#ifndef RANDX_TESTS_COMMON_PORTABLE_SAMPLING_CONTRACTS_HPP
#define RANDX_TESTS_COMMON_PORTABLE_SAMPLING_CONTRACTS_HPP

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <list>
#include <numeric>
#include <random>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>
#include "doctest.h"

namespace RandXTest::PortableSamplingFixtures
{
	constexpr std::uint64_t kSeed = 42;
	constexpr std::size_t kLargePopulation = 1'000'000'000;
	constexpr std::size_t kLargeSampleCount = 5;
	constexpr std::size_t kSmallPopulation = 8;
	constexpr std::size_t kDenseSampleCount = 6;
	constexpr std::size_t kSparseSampleCount = 3;
	constexpr std::uint64_t kWordMax = (std::numeric_limits<std::uint64_t>::max)();
	constexpr std::uint64_t kWord32Max = (std::numeric_limits<std::uint32_t>::max)();

	struct StationaryItem
	{
		explicit StationaryItem(int value) : value(value) {}
		StationaryItem(const StationaryItem&) = delete;
		StationaryItem& operator=(const StationaryItem&) = delete;
		StationaryItem(StationaryItem&&) = delete;
		StationaryItem& operator=(StationaryItem&&) = delete;

		friend void swap(StationaryItem& left, StationaryItem& right) noexcept
		{
			std::swap(left.value, right.value);
		}

		int value;
	};

	template <std::uint64_t Maximum, std::size_t N>
	struct ScriptedEngine
	{
		using result_type = std::uint64_t;
		static constexpr result_type min() { return 0; }
		static constexpr result_type max() { return Maximum; }

		explicit ScriptedEngine(std::array<result_type, N> script) : words(script) {}
		ScriptedEngine(const ScriptedEngine&) = delete;
		ScriptedEngine& operator=(const ScriptedEngine&) = delete;
		result_type operator()() { return words.at(calls++); }

		std::array<result_type, N> words;
		std::size_t calls = 0;
	};

	template <class Engine, class T, class = void>
	inline constexpr bool CanDrawInteger = false;

	template <class Engine, class T>
	inline constexpr bool CanDrawInteger<Engine, T, std::void_t<decltype(
		RandX::portable::RandInt(std::declval<Engine&>(), std::declval<T>(), std::declval<T>()))>> = true;

	template <class Engine, class Container, class = void>
	inline constexpr bool CanShuffle = false;

	template <class Engine, class Container>
	inline constexpr bool CanShuffle<Engine, Container, std::void_t<decltype(
		RandX::portable::RandShuffle(std::declval<Engine&>(), std::declval<Container&>()))>> = true;

	template <class Engine, class = void>
	inline constexpr bool CanSample = false;

	template <class Engine>
	inline constexpr bool CanSample<Engine, std::void_t<decltype(
		RandX::portable::RandSampleIndices(std::declval<Engine&>(), std::size_t{}, std::size_t{}))>> = true;

	static_assert(CanDrawInteger<std::mt19937, std::uint64_t>);
	static_assert(CanDrawInteger<std::mt19937_64, std::int64_t>);
	static_assert(CanDrawInteger<ScriptedEngine<kWord32Max, 1>, unsigned char>);
	static_assert(!CanDrawInteger<std::mt19937, bool>);
	static_assert(!CanDrawInteger<std::mt19937, double>);
	static_assert(!CanDrawInteger<std::minstd_rand, int>);
	static_assert(!CanDrawInteger<int, int>);
#if defined(__SIZEOF_INT128__)
	static_assert(!CanDrawInteger<std::mt19937_64, __int128>);
#endif
	static_assert(CanShuffle<std::mt19937, int[kSmallPopulation]>);
	static_assert(CanShuffle<std::mt19937, std::vector<bool>>);
	static_assert(CanShuffle<std::mt19937, std::array<StationaryItem, 2>>);
	static_assert(!CanShuffle<std::mt19937, const std::vector<int>>);
	static_assert(!CanShuffle<std::mt19937, std::list<int>>);
	static_assert(!CanShuffle<std::minstd_rand, std::vector<int>>);
	static_assert(CanSample<std::mt19937>);
	static_assert(CanSample<ScriptedEngine<kWordMax, 1>>);
	static_assert(!CanSample<std::minstd_rand>);
	static_assert(!CanSample<ScriptedEngine<kWord32Max - 1, 1>>);
	static_assert(!CanSample<int>);

	// 固定引擎上用完整置换数组作参考，逐步交换并读取末尾。
	inline std::vector<std::size_t> ReferenceIndices(
		std::mt19937_64& engine, std::size_t populationSize, std::size_t count)
	{
		std::vector<std::size_t> population(populationSize);
		std::iota(population.begin(), population.end(), std::size_t{0});
		std::vector<std::size_t> result;
		for (; result.size() < count; population.pop_back())
		{
			const auto size = population.size();
			const auto firstAccepted = (kWordMax % size + 1) % size;
			auto word = engine();
			while (word < firstAccepted)
				word = engine();
			std::swap(population[word % size], population.back());
			result.push_back(population.back());
		}
		return result;
	}

	inline void CheckIndices(std::vector<std::size_t> indices, std::size_t populationSize, std::size_t count)
	{
		REQUIRE(indices.size() == count);
		std::sort(indices.begin(), indices.end());
		CHECK(std::adjacent_find(indices.begin(), indices.end()) == indices.end());
		if (count != 0)
			CHECK(indices.back() < populationSize);
	}
}

TEST_SUITE("公共/基础/抽样")
{
	using namespace RandXTest::PortableSamplingFixtures;

	TEST_CASE("RandSampleIndices 默认与指定通用引擎抽取位置")
	{
		RandX::Xoshiro256StarStar engine{kSeed};
		RandX::Reseed(kSeed);
		CHECK(RandX::RandSampleIndices(kLargePopulation, kLargeSampleCount)
			== RandX::RandSampleIndices(engine, kLargePopulation, kLargeSampleCount));
		CHECK(RandX::DefaultEngine() == engine);

		std::minstd_rand limitedEngine(static_cast<std::minstd_rand::result_type>(kSeed));
		const auto originalEngine = limitedEngine;
		CHECK(RandX::RandSampleIndices(limitedEngine, 0, kLargeSampleCount).empty());
		CHECK(RandX::RandSampleIndices(limitedEngine, kLargePopulation, 0).empty());
		const auto excessCount = (std::numeric_limits<std::size_t>::max)();
		const std::vector<std::size_t> population{0, 1, 2, 3, 4, 5, 6, 7};
		CHECK(RandX::RandSampleIndices(limitedEngine, kSmallPopulation, kSmallPopulation) == population);
		CHECK(RandX::RandSampleIndices(limitedEngine, kSmallPopulation, excessCount) == population);
		CHECK(limitedEngine == originalEngine);
		const auto sample = RandX::RandSampleIndices(limitedEngine, excessCount, kLargeSampleCount);
		CheckIndices(sample, excessCount, kLargeSampleCount);
		CHECK_FALSE(limitedEngine == originalEngine);
		CheckIndices(RandX::RandSampleIndices(limitedEngine, kSmallPopulation, kDenseSampleCount),
			kSmallPopulation, kDenseSampleCount);
	}

	TEST_CASE("portable::RandInt 拒绝余数不完整的字并固定拼接顺序")
	{
		constexpr std::uint64_t reject = 5;
		constexpr std::uint64_t accept = 16;
		constexpr std::uint64_t sampleUpper = 9;
		constexpr std::uint64_t expected = 6;
		constexpr std::uint64_t next = 47;
		ScriptedEngine<kWordMax, 3> engine64({reject, accept, next});
		CHECK(RandX::portable::RandInt(engine64, std::uint64_t{0}, sampleUpper) == expected);
		CHECK(engine64.calls == 2);
		CHECK(engine64() == next);

		constexpr std::uint64_t low = 0x89ABCDEF;
		constexpr std::uint64_t high = 0x01234567;
		constexpr std::uint64_t combined = 0x0123456789ABCDEF;
		ScriptedEngine<kWord32Max, 7> engine32({reject, 0, accept, 0, low, high, next});
		CHECK(RandX::portable::RandInt(engine32, std::uint64_t{0}, sampleUpper) == expected);
		CHECK(engine32.calls == 4);
		CHECK(RandX::portable::RandInt(engine32, std::uint64_t{0}, kWordMax) == combined);
		CHECK(engine32() == next);
	}

	TEST_CASE("portable::RandInt 完整位宽与有符号区间映射")
	{
		constexpr std::int64_t min = (std::numeric_limits<std::int64_t>::min)();
		constexpr std::int64_t max = (std::numeric_limits<std::int64_t>::max)();
		constexpr auto lastNegativeOffset = static_cast<std::uint64_t>(max);
		constexpr auto zeroOffset = lastNegativeOffset + 1;
		ScriptedEngine<kWordMax, 5> engine({0, lastNegativeOffset, zeroOffset, kWordMax, kWordMax});
		CHECK(RandX::portable::RandInt(engine, min, max) == min);
		CHECK(RandX::portable::RandInt(engine, min, max) == -1);
		CHECK(RandX::portable::RandInt(engine, min, max) == 0);
		CHECK(RandX::portable::RandInt(engine, min, max) == max);
		CHECK(RandX::portable::RandInt(engine, std::uint64_t{0}, kWordMax) == kWordMax);

		constexpr auto almostFullUpper = kWordMax - 1;
		ScriptedEngine<kWordMax, 2> almostFull({0, kWordMax});
		CHECK(RandX::portable::RandInt(almostFull, std::uint64_t{0}, almostFullUpper) == 0);
		CHECK(almostFull.calls == 2);

		constexpr int lower = -10;
		constexpr int upper = -3;
		constexpr int single = -4;
		ScriptedEngine<kWordMax, 3> narrow({0, 7, kWordMax});
		CHECK_THROWS_AS(static_cast<void>(RandX::portable::RandInt(narrow, upper, lower)), std::invalid_argument);
		CHECK(RandX::portable::RandInt(narrow, single, single) == single);
		CHECK(narrow.calls == 0);
		CHECK(RandX::portable::RandInt(narrow, lower, upper) == lower);
		CHECK(RandX::portable::RandInt(narrow, lower, upper) == upper);

		using Byte = std::int8_t;
		constexpr auto byteMin = (std::numeric_limits<Byte>::min)();
		constexpr auto byteMax = (std::numeric_limits<Byte>::max)();
		CHECK(RandX::portable::RandInt(narrow, byteMin, byteMax) == byteMax);
	}

	TEST_CASE("portable 抽样洗牌和后继字匹配固定向量")
	{
		RandX::SplitMix64 engine{kSeed};
		constexpr int lower = -30;
		constexpr int upper = 27;
		constexpr int expectedInteger = -23;
		CHECK(RandX::portable::RandInt(engine, lower, upper) == expectedInteger);

		std::array<int, kSmallPopulation> values{};
		std::iota(values.begin(), values.end(), 0);
		const std::array<int, kSmallPopulation> expectedShuffle{7, 4, 1, 2, 5, 6, 0, 3};
		RandX::portable::RandShuffle(engine, values);
		CHECK(values == expectedShuffle);

		const std::vector<std::size_t> expectedSparse{
			612'482'005, 659'649'377, 985'837'523, 743'275'750, 113'058'614};
		CHECK(RandX::portable::RandSampleIndices(engine, kLargePopulation, kLargeSampleCount) == expectedSparse);
		const std::vector<std::size_t> expectedDense{7, 0, 2, 4, 1, 6};
		CHECK(RandX::portable::RandSampleIndices(engine, kSmallPopulation, kDenseSampleCount) == expectedDense);
		constexpr std::uint64_t nextWord = 0xB05ECA1A2972B860ULL;
		CHECK(engine() == nextWord);
	}

	TEST_CASE("portable::RandSampleIndices 同一置换过程覆盖稀疏和稠密边界")
	{
		std::mt19937_64 actual(kSeed);
		auto reference = actual;
		constexpr std::size_t population = 256;
		constexpr auto eighth = population / 8;
		constexpr auto quarter = population / 4;
		constexpr auto half = population / 2;
		std::mt19937_64 ordinary(kSeed);
		auto ordinary_reference = ordinary;
		for (const auto count : {kSparseSampleCount, eighth - 1, eighth, eighth + 1,
			quarter - 1, quarter, quarter + 1, half - 1, half, half + 1})
		{
			CAPTURE(count);
			CHECK(RandX::portable::RandSampleIndices(actual, population, count)
				== ReferenceIndices(reference, population, count));
			CHECK(actual == reference);

			std::vector<std::size_t> pool(population);
			std::iota(pool.begin(), pool.end(), std::size_t{0});
			const auto sample = RandX::RandSampleIndices(ordinary, population, count);
			REQUIRE(sample.size() == count);
			for (const auto value : sample)
			{
				std::uniform_int_distribution<std::uint64_t> pick(0, pool.size() - 1);
				const auto position = static_cast<std::size_t>(pick(ordinary_reference));
				CHECK(value == pool[position]);
				std::swap(pool[position], pool.back());
				pool.pop_back();
			}
			CHECK(ordinary == ordinary_reference);
		}
		constexpr std::size_t sparse_population = 32;
		constexpr auto tail = sparse_population - 1;
		ScriptedEngine<kWordMax, kSparseSampleCount> sparse({tail - 1, tail, tail - 1});
		const std::vector<std::size_t> movedTail{tail - 1, 0, tail};
		CHECK(RandX::portable::RandSampleIndices(sparse, sparse_population, kSparseSampleCount) == movedTail);
		CHECK(sparse.calls == kSparseSampleCount);

		const auto largestPopulation = (std::numeric_limits<std::size_t>::max)();
		CheckIndices(RandX::portable::RandSampleIndices(actual, largestPopulation, kLargeSampleCount),
			largestPopulation, kLargeSampleCount);
	}

	TEST_CASE("portable 边界操作保持引擎状态并支持代理引用")
	{
		ScriptedEngine<kWordMax, 0> unused({});
		CHECK(RandX::portable::RandSampleIndices(unused, kLargePopulation, 0).empty());
		CHECK(RandX::portable::RandSampleIndices(unused, 0, kLargeSampleCount).empty());
		const std::vector<std::size_t> population{0, 1, 2, 3, 4, 5, 6, 7};
		CHECK(RandX::portable::RandSampleIndices(unused, kSmallPopulation, kSmallPopulation) == population);
		CHECK(RandX::portable::RandSampleIndices(unused, kSmallPopulation, kLargePopulation) == population);

		std::vector<int> empty;
		std::array<int, 1> singleton{31};
		RandX::portable::RandShuffle(unused, empty);
		RandX::portable::RandShuffle(unused, singleton);
		CHECK(unused.calls == 0);

		ScriptedEngine<kWordMax, 2> swaps({1, 0});
		std::vector<bool> flags{true, false, false};
		RandX::portable::RandShuffle(swaps, flags);
		CHECK((flags == std::vector<bool>{false, true, false}));
		CHECK(swaps.calls == 2);

		constexpr int firstValue = 12;
		constexpr int secondValue = 27;
		std::array<StationaryItem, 2> items{StationaryItem{firstValue}, StationaryItem{secondValue}};
		ScriptedEngine<kWordMax, 1> exchange({0});
		RandX::portable::RandShuffle(exchange, items);
		CHECK(items.front().value == secondValue);
		CHECK(items.back().value == firstValue);
		CHECK(exchange.calls == 1);
	}
}

#endif
