#ifndef RANDX_TESTS_COMMON_WEIGHTED_SAMPLING_CONTRACTS_HPP
#define RANDX_TESTS_COMMON_WEIGHTED_SAMPLING_CONTRACTS_HPP

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <forward_list>
#include <limits>
#include <random>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>
#include "doctest.h"

namespace RandXTest::WeightedSampling
{
using Indices = std::vector<std::size_t>;

template <class Word, std::size_t Size>
struct ScriptedEngine
{
    using result_type = Word;
    inline static constexpr auto Lowest = (std::numeric_limits<Word>::min)();
    inline static constexpr auto Highest = (std::numeric_limits<Word>::max)();
    inline static constexpr auto Middle = Highest / 2;

    explicit ScriptedEngine(std::array<Word, Size> script) : words(script) {}
    ScriptedEngine(const ScriptedEngine&) = delete;
    ScriptedEngine& operator=(const ScriptedEngine&) = delete;
    static constexpr Word min() { return Lowest; }
    static constexpr Word max() { return Highest; }

    Word operator()()
    {
        const std::size_t index = calls++;
        if (index == words.size())
            throw std::runtime_error("权重抽样引擎脚本已用完");
        return words[index];
    }

    std::array<Word, Size> words;
    std::size_t calls = 0;
};

struct WeightSentinel
{
    const int* end{};

    friend bool operator==(const int* it, WeightSentinel s) { return it == s.end; }
    friend bool operator==(WeightSentinel s, const int* it) { return it == s; }
    friend bool operator!=(const int* it, WeightSentinel s) { return !(it == s); }
    friend bool operator!=(WeightSentinel s, const int* it) { return !(it == s); }
};

struct WeightRange
{
    using value_type = int;
    using size_type = std::size_t;
    std::array<int, 4> values{1, 0, 3, 2};
    bool empty() const { return values.empty(); }

    friend const int* begin(const WeightRange& range) { return range.values.data(); }
    friend WeightSentinel end(const WeightRange& range)
    {
        return {range.values.data() + range.values.size()};
    }
};

struct UntouchedWeights
{
    const int* begin() const { throw std::runtime_error("开始遍历权重"); }
    const int* end() const { throw std::runtime_error("结束遍历权重"); }
};

template <class T, class = void>
struct HasWeightedSample : std::false_type {};

template <class T>
struct HasWeightedSample<T, std::void_t<decltype(
    RandX::RandWeightedSampleIndices(std::declval<const T&>(), std::declval<std::size_t>()))>>
    : std::true_type {};

static_assert(HasWeightedSample<std::array<double, 3>>::value);
static_assert(HasWeightedSample<std::forward_list<int>>::value);
static_assert(HasWeightedSample<WeightRange>::value);
static_assert(std::is_constructible_v<RandX::WeightedIndexDistribution, const WeightRange&>);
static_assert(!HasWeightedSample<std::vector<bool>>::value);

constexpr std::size_t PopulationSize = 4;
using Weights = std::array<unsigned, PopulationSize>;
constexpr std::size_t SubsetCount = std::size_t{1} << PopulationSize;
using Probabilities = std::array<long double, SubsetCount>;

struct ProbabilityCase
{
    Weights weights;
    std::size_t count;
};

constexpr std::array<ProbabilityCase, 3> ProbabilityCases{{
    {{1, 2, 3, 4}, 2},
    {{2, 0, 2, 2}, 2},
    {{0, 1, 9, 0}, 1},
}};
constexpr std::size_t Trials = 65'536;
constexpr std::uint64_t Seed = 0x725EF19BULL;
constexpr long double FamilyError = 1e-6L;
constexpr std::size_t Comparisons = ProbabilityCases.size() * SubsetCount;

inline std::size_t IndexBit(std::size_t index)
{
    return std::size_t{1} << index;
}

inline void EnumerateProbabilities(const Weights& weights, std::size_t count,
    std::size_t chosen, long double probability, Probabilities& result)
{
    if (count == 0)
    {
        result[chosen] += probability;
        return;
    }

    unsigned total = 0;
    for (std::size_t i = 0; i < weights.size(); ++i)
    {
        if ((chosen & IndexBit(i)) == 0)
            total += weights[i];
    }
    for (std::size_t i = 0; i < weights.size(); ++i)
    {
        const auto bit = IndexBit(i);
        if (weights[i] != 0 && (chosen & bit) == 0)
            EnumerateProbabilities(weights, count - 1, chosen | bit,
                probability * weights[i] / total, result);
    }
}
}

TEST_SUITE("公共/基础/抽样")
{
    using namespace RandXTest::WeightedSampling;

    TEST_CASE("带权抽样与分布支持自定义首尾函数和异型哨兵")
    {
        const WeightRange range;
        const Indices positive{0, 2, 3};
        RandX::Xoshiro256StarStar actual{Seed};
        auto reference = actual;
        CHECK(RandX::RandWeightedSampleIndices(range, 0).empty());
        CHECK(RandX::RandWeightedSampleIndices(actual, range, positive.size()) == positive);
        CHECK(actual.serialize() == reference.serialize());

        constexpr std::size_t count = 2;
        CHECK(RandX::RandWeightedSampleIndices(actual, range, count)
            == RandX::RandWeightedSampleIndices(reference, range.values, count));
        RandX::WeightedIndexDistribution distribution(range);
        CHECK(distribution(actual) == RandX::RandWeighted(reference, range));
        CHECK(actual.serialize() == reference.serialize());
    }

    TEST_CASE("RandWeightedSampleIndices 零请求和全取保留引擎状态")
    {
        const UntouchedWeights untouched;
        ScriptedEngine<std::uint64_t, 0> engine{{}};
        RandX::Reseed(Seed);
        const auto state = RandX::DefaultEngine().serialize();
        CHECK(RandX::RandWeightedSampleIndices(untouched, 0).empty());
        CHECK(RandX::RandWeightedSampleIndices(engine, untouched, 0).empty());

        const std::forward_list<double> weights{0.0, 3.0, -0.0, 3.0, 0.0, 5.0};
        const Indices expected{1, 3, 5};
        CHECK(RandX::RandWeightedSampleIndices(weights, expected.size()) == expected);
        CHECK(RandX::RandWeightedSampleIndices(engine, weights, expected.size()) == expected);
        CHECK(RandX::DefaultEngine().serialize() == state);
        CHECK(engine.calls == 0);
    }

    TEST_CASE("RandWeightedSampleIndices 随机抽取前校验全部权重与数量")
    {
        using Limits = std::numeric_limits<double>;
        const std::array<std::vector<double>, 6> invalid{{
            {},
            {0.0, -0.0},
            {1.0, 3.0, -2.0},
            {1.0, 3.0, Limits::quiet_NaN()},
            {1.0, 3.0, Limits::infinity()},
            {1.0, 3.0, -Limits::infinity()},
        }};
        ScriptedEngine<std::uint64_t, 0> engine{{}};
        RandX::Reseed(Seed);
        const auto state = RandX::DefaultEngine().serialize();
        constexpr std::size_t request = 1;
        for (const auto& weights : invalid)
        {
            CHECK_THROWS_AS((void)RandX::RandWeightedSampleIndices(engine, weights, request), std::invalid_argument);
            CHECK_THROWS_AS((void)RandX::RandWeightedSampleIndices(weights, request), std::invalid_argument);
        }

        const int signedWeights[]{1, 3, -2};
        const unsigned insufficient[]{0, 3};
        constexpr auto oversized = (std::numeric_limits<std::size_t>::max)();
        CHECK_THROWS_AS((void)RandX::RandWeightedSampleIndices(engine, signedWeights, request), std::invalid_argument);
        CHECK_THROWS_AS((void)RandX::RandWeightedSampleIndices(engine, insufficient, oversized), std::invalid_argument);
        CHECK_THROWS_AS((void)RandX::RandWeightedSampleIndices(insufficient, oversized), std::invalid_argument);
        CHECK(RandX::DefaultEngine().serialize() == state);
        CHECK(engine.calls == 0);
    }

    TEST_CASE("RandWeightedSampleIndices 同种子复现结果和完整引擎状态")
    {
        const std::uint64_t weights[]{1, 0, 5, (std::numeric_limits<std::uint64_t>::max)(), 5};
        RandX::Reseed(Seed);
        RandX::Xoshiro256StarStar explicitEngine{Seed};
        RandX::Xoshiro256StarStar expectedEngine{Seed};
        const std::size_t positiveCount = 4;

        for (const std::size_t request : {std::size_t{1}, std::size_t{2}, std::size_t{3}})
        {
            const auto before = RandX::DefaultEngine().serialize();
            const auto explicitResult = RandX::RandWeightedSampleIndices(explicitEngine, weights, request);
            CHECK(RandX::DefaultEngine().serialize() == before);
            const auto implicitResult = RandX::RandWeightedSampleIndices(weights, request);
            CHECK(implicitResult == explicitResult);
            expectedEngine.discard(positiveCount);
            CHECK(explicitEngine.serialize() == expectedEngine.serialize());
            CHECK(RandX::DefaultEngine().serialize() == expectedEngine.serialize());
        }
    }

    TEST_CASE("RandWeightedSampleIndices 开区间端点与极端权重保留有限排序键")
    {
        using Engine = ScriptedEngine<std::uint64_t, 4>;
        using Limits = std::numeric_limits<long double>;
        constexpr long double tiny = Limits::denorm_min();
        constexpr long double large = (Limits::max)();
        constexpr std::size_t pair = 2;
        const std::array weights{tiny, large, 0.0L, tiny, large};
        Engine extremes{{Engine::Highest, Engine::Lowest, Engine::Highest, Engine::Lowest}};
        const Indices dominant{1, 4};
        CHECK(RandX::RandWeightedSampleIndices(extremes, weights, pair) == dominant);
        CHECK(extremes.calls == extremes.words.size());

        using PairEngine = ScriptedEngine<std::uint64_t, pair>;
        const std::array subnormals{tiny, tiny};
        PairEngine subnormalRace{{PairEngine::Lowest, PairEngine::Middle}};
        const Indices second{1};
        CHECK(RandX::RandWeightedSampleIndices(subnormalRace, subnormals, second.size()) == second);

        const std::array maxima{large, large};
        PairEngine maximumRace{{PairEngine::Highest - 1, PairEngine::Highest}};
        const Indices first{0};
        CHECK(RandX::RandWeightedSampleIndices(maximumRace, maxima, first.size()) == first);
    }

    TEST_CASE("RandWeightedSampleIndices 按位置处理等权键、字宽和引擎异常")
    {
        using Engine64 = ScriptedEngine<std::uint64_t, 3>;
        const int weights[]{2, 0, 2, 2};
        const Indices firstTwo{0, 2};
        Engine64 equal{{Engine64::Middle, Engine64::Middle, Engine64::Middle}};
        CHECK(RandX::RandWeightedSampleIndices(equal, weights, firstTwo.size()) == firstTwo);
        CHECK(equal.calls == equal.words.size());

        using Engine32 = ScriptedEngine<std::uint32_t, 6>;
        Engine32 full32{{Engine32::Highest, Engine32::Lowest,
            Engine32::Lowest, Engine32::Highest, Engine32::Highest, Engine32::Middle}};
        const Indices indexWithLargestHighWord{2};
        CHECK(RandX::RandWeightedSampleIndices(full32, weights, indexWithLargestHighWord.size())
            == indexWithLargestHighWord);
        CHECK(full32.calls == full32.words.size());

        std::minstd_rand offsetEngine{Seed};
        const auto offsetResult = RandX::RandWeightedSampleIndices(offsetEngine, weights, firstTwo.size());
        REQUIRE(offsetResult.size() == firstTwo.size());
        CHECK(offsetResult.front() < offsetResult.back());
        CHECK(weights[offsetResult.front()] > 0);
        CHECK(weights[offsetResult.back()] > 0);

        using ThrowingEngine = ScriptedEngine<std::uint64_t, 1>;
        ThrowingEngine throwing{{ThrowingEngine::Middle}};
        CHECK_THROWS_WITH((void)RandX::RandWeightedSampleIndices(throwing, weights, firstTwo.size()),
            "权重抽样引擎脚本已用完");
        CHECK(throwing.calls == throwing.words.size() + 1);
    }

    TEST_CASE("RandWeightedSampleIndices 子集频率符合逐轮比例抽样的独立参考")
    {
        const long double threshold = std::sqrt(std::log(2 * Comparisons / FamilyError) / (2 * Trials));
        for (const auto& example : ProbabilityCases)
        {
            Probabilities probabilities{};
            EnumerateProbabilities(example.weights, example.count, 0, 1.0L, probabilities);
            std::array<std::size_t, SubsetCount> observed{};
            RandX::Xoshiro256StarStar engine{Seed};
            for (std::size_t trial = 0; trial < Trials; ++trial)
            {
                const auto sample = RandX::RandWeightedSampleIndices(engine, example.weights, example.count);
                REQUIRE(sample.size() == example.count);
                CHECK(std::is_sorted(sample.begin(), sample.end()));
                std::size_t subset = 0;
                for (const auto index : sample)
                {
                    REQUIRE(index < example.weights.size());
                    CHECK((subset & IndexBit(index)) == 0);
                    subset |= IndexBit(index);
                }
                ++observed[subset];
            }

            for (std::size_t subset = 0; subset < observed.size(); ++subset)
            {
                INFO("子集位图：" << subset << "，抽取数量：" << example.count);
                const auto probability = probabilities[subset];
                if (probability == 0)
                    CHECK(observed[subset] == 0);
                else
                    CHECK(std::abs(static_cast<long double>(observed[subset]) / Trials - probability) <= threshold);
            }
        }
    }
}

#endif
